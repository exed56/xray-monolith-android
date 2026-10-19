#include "texprep.h"
#include "texture_convert.h"

#include "../../Common/Platform.hpp"
#include "../../xrCore/xrCore.h"
#include "../../xrCore/LocatorAPI.h"
#include "../../xrCore/FS.h"
#include "../../xrCore/xrDebug.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace texprep
{
const char* const kMarkerFileName = "texcache.info";
// Records what each converted container was built from (see RunWithFileSystem).
// Internal to the preparation; the launcher only reads the marker above.
const char* const kListFileName = "texcache.lst";

namespace
{
// A cancellation test on every texture keeps the latency of the Cancel button
// low without polling a semaphore.
constexpr int kProgressIntervalMs = 250;
// More workers do not help: ASTC encoding is CPU bound and 4 GB devices need
// memory and cores left for the system. The remaining threads stay idle.
constexpr unsigned kMaxWorkers = 4;

bool FileExists(const char* path)
{
    struct stat info;
    return stat(path, &info) == 0 && (info.st_mode & S_IFMT) == S_IFREG;
}

void EnsureParentDirectory(const std::string& path)
{
    const size_t slash = path.rfind('/');
    if (slash == std::string::npos)
        return;
    const std::string directory = path.substr(0, slash);
    for (size_t i = 1; i <= directory.size(); ++i)
    {
        if (i == directory.size() || directory[i] == '/')
            ::mkdir(directory.substr(0, i).c_str(), 0775);
    }
}

bool WriteFile(const std::string& path, const void* data, size_t size)
{
    EnsureParentDirectory(path);

    // Write to a temporary file first and rename afterwards: a run that is
    // killed halfway must not leave a truncated container behind that a later
    // "skip already converted" pass would trust.
    const std::string temporary = path + ".tmp";
    FILE* file = fopen(temporary.c_str(), "wb");
    if (!file)
        return false;

    const bool wrote = size == 0 || fwrite(data, 1, size, file) == size;
    const bool closed = fclose(file) == 0;
    if (!wrote || !closed)
    {
        ::unlink(temporary.c_str());
        return false;
    }

    if (::rename(temporary.c_str(), path.c_str()) != 0)
    {
        ::unlink(temporary.c_str());
        return false;
    }
    return true;
}

std::string ReplaceExtension(const std::string& name, const char* extension)
{
    const size_t dot = name.rfind('.');
    return dot == std::string::npos ? name + extension : name.substr(0, dot) + extension;
}

std::string PathInDirectory(const char* directory, const char* fileName)
{
    std::string path(directory);
    if (!path.empty() && path.back() != '/')
        path += '/';
    path += fileName;
    return path;
}

// What a container was built from. The engine can start serving a name from a
// different source without the name changing: installing a mod archive makes
// its copy of "textures/act/act_x.dds" the one FS.r_open() returns. The size
// alone does not give that away -- DXT data has a size fixed by the texture
// dimensions -- so the modification time is part of the record: entries inside
// a .db carry the modification time of that archive (LocatorAPI::LoadArchive),
// loose files the one of the file itself.
struct SourceRecord
{
    long size = 0;
    long long timeWrite = 0;
};

using SourceRecords = std::map<std::string, SourceRecord>;

SourceRecords ReadSourceRecords(const std::string& path)
{
    SourceRecords records;

    FILE* file = fopen(path.c_str(), "rb");
    if (!file)
        return records;

    char line[1024];
    while (fgets(line, sizeof(line), file))
    {
        long size = 0;
        long long timeWrite = 0;
        int offset = 0;
        if (sscanf(line, "%ld %lld %n", &size, &timeWrite, &offset) != 2 || offset <= 0)
            continue; // damaged line: treated as "no record", which converts again

        std::string name(line + offset);
        while (!name.empty() && (name.back() == '\n' || name.back() == '\r'))
            name.pop_back();
        if (!name.empty())
            records[name] = SourceRecord{ size, timeWrite };
    }

    fclose(file);
    return records;
}

bool WriteSourceRecords(const std::string& path, const SourceRecords& records)
{
    std::string text;
    text.reserve(records.size() * 48);
    for (const auto& entry : records)
    {
        text += std::to_string(entry.second.size);
        text += ' ';
        text += std::to_string(entry.second.timeWrite);
        text += ' ';
        text += entry.first;
        text += '\n';
    }
    return WriteFile(path, text.data(), text.size());
}

// Drops the container of a texture so that the next pass rebuilds it from
// whatever the file system serves now. The source (an archive entry, a loose
// .dds) is never touched, and the renderer falls back to it in the meantime.
bool RemoveContainer(const std::string& relative)
{
    string_path canonical;
    FS.update_path(canonical, "$game_textures$", ReplaceExtension(relative, ".ktx2").c_str());
    convert_path_separators(canonical);
    return ::remove(canonical) == 0;
}

bool WriteMarker(const char* gameDir, size_t converted, size_t skipped, size_t failed, size_t stale, size_t removed)
{
    std::string text;
    text += "# OpenXRay Android: textures converted to ASTC 4x4 on the device.\n";
    text += "# Delete this file to make the launcher convert again.\n";
    text += "schema=1\n";
    text += "format=astc\n";
    text += "block=4x4\n";
    text += "quality=medium\n";
    text += "converted=" + std::to_string(converted) + "\n";
    text += "skipped=" + std::to_string(skipped) + "\n";
    text += "failed=" + std::to_string(failed) + "\n";
    text += "stale=" + std::to_string(stale) + "\n";
    text += "removed=" + std::to_string(removed) + "\n";

    return WriteFile(PathInDirectory(gameDir, kMarkerFileName), text.data(), text.size());
}

Status RunWithFileSystem(const char* gameDir, IProgress& progress)
{
    ZoneScoped;

    // Everything the engine can find below "$game_textures$" -- physical
    // gamedata files, archive entries, mods and patches alike -- is listed
    // here with the exact names the renderer will look up later.
    FS_FileSet files;
    FS.file_list(files, "$game_textures$", FS_ListFiles, "*.dds");

    std::vector<std::string> items;
    items.reserve(files.size());
    SourceRecords current;
    for (const FS_File& entry : files)
    {
        const std::string name = entry.name.c_str();
        items.push_back(name);
        current[name] = SourceRecord{ long(entry.size), (long long)entry.time_write };
    }

    const size_t total = items.size();
    Msg("* [texprep] textures found: %zu", total);

    // A container is only valid for the data it was built from. A mod archive
    // that starts (or stops) overriding a texture changes the source behind
    // the name, and so does a replaced .db: drop the containers whose record
    // no longer matches and let the pass below rebuild them. Containers whose
    // source is gone completely (a removed mod brought it) are dropped as
    // well, otherwise the renderer would keep drawing a texture that is no
    // longer part of the game.
    const std::string recordsPath = PathInDirectory(gameDir, kListFileName);
    const SourceRecords previous = ReadSourceRecords(recordsPath);
    size_t staleCount = 0;
    size_t orphanCount = 0;
    for (const auto& record : previous)
    {
        const auto found = current.find(record.first);
        if (found == current.end())
        {
            if (RemoveContainer(record.first))
                ++orphanCount;
            continue;
        }
        if (found->second.size != record.second.size || found->second.timeWrite != record.second.timeWrite)
        {
            if (RemoveContainer(record.first))
                ++staleCount;
        }
    }
    if (staleCount || orphanCount)
        Msg("* [texprep] dropped containers: %zu with changed data, %zu without source", staleCount, orphanCount);

    // Same rule for containers the list knows nothing about (written by an
    // older preparation, or left over after the source was removed before the
    // list existed): a container without its source has to go, otherwise the
    // renderer keeps drawing a texture that is no longer part of the game.
    // Files listed under "$game_textures$" that came from the current run are
    // not visible to this scan yet, so they are not touched.
    //
    // Sources other than .dds are the PC pipeline's domain
    // (tools/convert_gamedata.py converts .tga and .png as well), so a
    // container that still has one of those is left alone.
    FS_FileSet containers;
    FS.file_list(containers, "$game_textures$", FS_ListFiles, "*.ktx2");
    size_t sweptOrphans = 0;
    for (const FS_File& entry : containers)
    {
        const std::string container = entry.name.c_str();
        const std::string source = ReplaceExtension(container, ".dds");
        if (current.find(source) != current.end())
            continue;
        if (FS.exist("$game_textures$", ReplaceExtension(container, ".tga").c_str()) ||
            FS.exist("$game_textures$", ReplaceExtension(container, ".png").c_str()))
            continue;
        if (RemoveContainer(source))
            ++sweptOrphans;
    }
    if (sweptOrphans)
        Msg("* [texprep] removed %zu leftover container(s)", sweptOrphans);
    orphanCount += sweptOrphans;

    const unsigned hardwareThreads = std::max(1u, std::thread::hardware_concurrency());
    const unsigned workerCount = std::min(hardwareThreads, kMaxWorkers);

    std::atomic<size_t> nextIndex{ 0 };
    std::atomic<size_t> lastIndex{ 0 };
    std::atomic<size_t> doneCount{ 0 };
    std::atomic<size_t> convertedCount{ 0 };
    std::atomic<size_t> skippedCount{ 0 };
    std::atomic<size_t> failedCount{ 0 };
    std::atomic<bool> stop{ false };
    std::atomic<bool> encoderFailed{ false };
    std::atomic<bool> userCancelled{ false };

    const auto worker = [&]()
    {
        // One encoder per thread: astcenc contexts are not thread-safe.
        TextureConverter converter;
        if (!converter.IsReady())
        {
            Msg("! [texprep] ASTC encoder could not be initialised");
            encoderFailed.store(true);
            stop.store(true);
            return;
        }

        std::vector<uint8_t> container;
        for (;;)
        {
            if (stop.load())
                return;

            const size_t index = nextIndex.fetch_add(1);
            if (index >= items.size())
                return;

            lastIndex.store(index);
            const std::string& relative = items[index];

            // The converted texture lives in the physical gamedata folder, so
            // no search path changes are needed: the file system scans that
            // folder on start and finds "<name>.ktx2" next to "<name>.dds".
            string_path canonical;
            FS.update_path(canonical, "$game_textures$", ReplaceExtension(relative, ".ktx2").c_str());
            convert_path_separators(canonical);

            if (FileExists(canonical))
            {
                skippedCount.fetch_add(1);
                doneCount.fetch_add(1);
                continue;
            }

            IReader* reader = FS.r_open("$game_textures$", relative.c_str());
            if (!reader)
            {
                Msg("! [texprep] cannot read texture '%s'", relative.c_str());
                failedCount.fetch_add(1);
                doneCount.fetch_add(1);
                continue;
            }

            container.clear();
            const TextureConverter::Outcome outcome = converter.Convert(reader->pointer(), reader->length(), container);
            FS.r_close(reader);

            switch (outcome)
            {
            case TextureConverter::Outcome::Converted:
                if (WriteFile(canonical, container.data(), container.size()))
                    convertedCount.fetch_add(1);
                else
                {
                    Msg("! [texprep] cannot write '%s'", canonical);
                    failedCount.fetch_add(1);
                }
                break;
            case TextureConverter::Outcome::Skipped:
                // Cubemaps and formats the engine can only sample as DDS keep
                // their original file; the renderer falls back to it.
                skippedCount.fetch_add(1);
                break;
            case TextureConverter::Outcome::Failed:
                Msg("! [texprep] ASTC encoding failed for '%s'", relative.c_str());
                encoderFailed.store(true);
                stop.store(true);
                break;
            }

            doneCount.fetch_add(1);
        }
    };

    progress.OnProgress(0, total, "");

    std::vector<std::thread> workers;
    workers.reserve(workerCount);
    for (unsigned i = 0; i < workerCount; ++i)
        workers.emplace_back(worker);

    // Progress is reported from this thread only, so the JNI bridge never has
    // to attach a worker thread to the virtual machine.
    while (doneCount.load() < total && !stop.load())
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(kProgressIntervalMs));

        const size_t index = lastIndex.load();
        const char* current = index < items.size() ? items[index].c_str() : "";
        progress.OnProgress(doneCount.load(), total, current);

        if (progress.IsCancelled())
        {
            userCancelled.store(true);
            stop.store(true);
        }
    }

    for (std::thread& workerThread : workers)
        workerThread.join();

    progress.OnProgress(doneCount.load(), total, "");

    const size_t converted = convertedCount.load();
    const size_t skipped = skippedCount.load();
    const size_t failed = failedCount.load();
    Msg("* [texprep] done: converted %zu, skipped %zu, failed %zu of %zu", converted, skipped, failed, total);

    if (userCancelled.load())
        return Status::Cancelled;
    if (encoderFailed.load())
        return Status::Error;

    // Remember what the containers were built from, even when the run did not
    // finish: the names are the same, the pass above rebuilds whatever is
    // missing next time.
    if (!WriteSourceRecords(recordsPath, current))
        Msg("! [texprep] cannot write the texture cache list");

    // A marker is written even when nothing had to be converted: that means
    // "this installation has been checked" and keeps the launcher from running
    // the preparation again on every start.
    if (!WriteMarker(gameDir, converted, skipped, failed, staleCount, orphanCount))
    {
        Msg("! [texprep] cannot write the texture cache marker");
        return Status::Error;
    }

    return Status::Success;
}
} // namespace

Status Run(const char* gameDir, IProgress& progress)
{
    if (!gameDir || !gameDir[0])
        return Status::Error;

    // The file system needs fsgame.ltx to learn where the game data lives. The
    // launcher copies it out of the APK before the first preparation run; a
    // missing file means the game has never been started (or imported) yet.
    if (!FileExists(PathInDirectory(gameDir, "fsgame.ltx").c_str()))
    {
        Msg("! [texprep] no fsgame.ltx in '%s': game data is not in place yet", gameDir);
        return Status::NotInstalled;
    }

    // "-game_path" makes the file system treat exactly this directory as
    // $fs_root$, the same way OpenXRayActivity starts the game.
    std::string commandLine = "-game_path \"";
    commandLine += gameDir;
    commandLine += "\"";

    // xrDebug::Initialize installs the crash handler; Core.Initialize brings up
    // the file system with the archives, mods and patches, so the texture list
    // matches the one the game will see. Note that the game runs in a separate
    // process (see AndroidManifest.xml), so this initialisation never overlaps
    // with the engine's own.
    xrDebug::Initialize(commandLine.c_str());
    // XR_MONOLITH_PORT: в монолите API инициализации ядра называется
    // _initialize(имя_приложения, колбэк_лога, инициализировать_фс, имя_фс).
    Core._initialize("texprep", 0, TRUE, "fsgame.ltx");

    const Status status = RunWithFileSystem(gameDir, progress);

    // Leave the process clean: archives closed, worker threads stopped, log
    // flushed -- the same sequence the standalone tools use after Core init.
    Core._destroy();
    return status;
}
} // namespace texprep
