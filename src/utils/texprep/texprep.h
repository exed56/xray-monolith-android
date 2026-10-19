#pragma once

#include <cstddef>

// On-device texture preparation ("texprep").
//
// The Android launcher (TexPrepActivity.java) calls into this library before a
// game starts: it walks every texture the engine can see -- loose files plus
// the gamedata.db*/resources.db* archives, mods and patches included -- and
// writes an ASTC 4x4 KTX container next to the original for each one. On the
// next start the GLES renderer picks the .ktx2 files up (see the extension
// order in glTexture.cpp) and uploads them without a CPU decode.
//
// The conversion is resumable: textures that are already converted are
// skipped, so a cancelled or interrupted run can simply be started again.
// Mods and patches are mounted on top of the game data, so the source that
// wins for a name decides what goes into its container: installing a mod
// archive rebuilds the containers it overrides, removing it restores the
// originals (see kListFileName below).
// The desktop equivalent of this pipeline is tools/convert_gamedata.py.

namespace texprep
{
enum class Status : int
{
    Success = 0,
    Error = 1,
    Cancelled = 2,    // the user cancelled the progress dialog
    NotInstalled = 3, // no fsgame.ltx next to the archives yet
};

// Implemented by the JNI bridge. All calls happen on the thread that runs
// Run(), which keeps the JNI side free of thread attachment code; the workers
// only update counters.
class IProgress
{
public:
    virtual ~IProgress() = default;

    // `current` is the relative name of the texture a worker is processing at
    // the moment of the call and may be empty.
    virtual void OnProgress(size_t done, size_t total, const char* current) = 0;

    // Consulted together with OnProgress; returning true stops the run and
    // makes Run() return Status::Cancelled.
    virtual bool IsCancelled() = 0;
};

// Converts the textures of the game installed in `gameDir` (for example
// /storage/emulated/0/OpenXRay/cop) and writes the cache marker the launcher
// checks before the next start. `gameDir` must contain fsgame.ltx, i.e. the
// game must have been started at least once before.
Status Run(const char* gameDir, IProgress& progress);

// Marker file written into the game directory on success. The launcher reads
// it to decide whether another preparation run is needed; keep the name and
// the "schema=/format=" fields in sync with LauncherActivity.java.
extern const char* const kMarkerFileName;

// Second file written into the game directory: which container was built from
// which data (size and modification time of the source). Run() uses it to
// rebuild containers after a mod archive starts (or stops) overriding a
// texture; the launcher does not care about it.
extern const char* const kListFileName;
} // namespace texprep
