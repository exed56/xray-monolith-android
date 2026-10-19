package org.monolith;

import android.content.Context;
import android.net.Uri;
import android.provider.OpenableColumns;

import java.io.BufferedOutputStream;
import java.io.EOFException;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.concurrent.atomic.AtomicBoolean;

/**
 * Imports a desktop Monolith distribution (or any archive with the same shape)
 * into the per-game folders the engine actually mounts.
 *
 * Layout produced by a stock Windows build:
 *
 *   OpenXray/soc/gamedata.db0 ...          (Shadow of Chernobyl)
 *   OpenXray/cop/{levels,resources,localization,mp,patches}/*.db
 *
 * The outer "OpenXray/" wrapper is stripped, the per-game folder is mapped onto
 * &lt;base&gt;/&lt;mode&gt;/, and everything the engine never reads on Android
 * (the Windows DLLs, EXEs and launchers) is skipped: that is ~10 MB here, but a
 * fan-made repack can carry hundreds of megabytes of it.
 *
 * Import is resumable: an entry whose destination already exists with the same
 * size is skipped, so re-running after an interrupted 4 GB import only writes
 * what is missing.
 */
final class ZipImporter {

    private static final String TAG = "ZipImporter";

    /** Folders recognised as a game, mapped onto the launcher folder name. */
    private static final Map<String, String> GAME_FOLDERS = new LinkedHashMap<>();
    static {
        GAME_FOLDERS.put("soc", "soc");
        GAME_FOLDERS.put("shoc", "soc");
        GAME_FOLDERS.put("cs", "cs");
        GAME_FOLDERS.put("cop", "cop");
    }

    /**
     * Top-level folders inside a game that are never imported.
     *
     * bin/dedicated are the Windows binaries. _appdata_ is the engine's own
     * per-user state -- user.ltx, imgui.ini, logs/ and the savedgames/ and
     * cdb_cache/ subfolders -- and a distribution zip built off somebody's
     * machine ships THEIR copy of it, so unpacking it would silently overwrite
     * the player's settings, logs and saves. __macosx/.git are packaging noise.
     */
    private static final String SKIP_DIRS = "bin,dedicated,__macosx,.git,_appdata_,appdata";
    private static final String SKIP_EXTS =
            ".exe,.dll,.bat,.cmd,.com,.pdb,.manifest,.msi,.url,.lnk,"
            + ".lnk,.gitignore,.gitattributes,.ds_store,thumbs.db,.md,.txt,.nfo";

    /**
     * The distribution's own fsgame.ltx is skipped: it is the retail/desktop
     * one and carries no $arch_dir* mount points, so with it in place the engine
     * mounts zero archives and dies with "Cannot find file system.ltx". The app
     * installs its own correct copy on every launch.
     */
    private static final String SKIP_FILES = "fsgame.ltx";

    private static final int BUFFER = 256 * 1024;

    interface Callback {
        void onStart(String zipName, int usableBytesEstimate);
        void onProgress(String currentFile, long bytesDone, long bytesTotal);
        void onFinished(Result result);
        void onFailed(String message, Throwable cause);
    }

    static final class Result {
        final Map<String, Integer> archivesPerGame = new LinkedHashMap<>();
        long bytesWritten;
        long bytesSkipped;
        int filesWritten;
        int filesSkipped;
        /** Entries that are not game content: Windows binaries, docs, saves. */
        int filesJunk;
        /** Entries that are game content but could not be read or written. */
        int filesFailed;
        final List<String> failedEntries = new ArrayList<>();
        final List<String> skippedSamples = new ArrayList<>();
        final List<String> games = new ArrayList<>();
    }

    private final AtomicBoolean cancelled = new AtomicBoolean(false);

    /** Returns true once the user asked to stop. */
    boolean isCancelled() {
        return cancelled.get();
    }

    void cancel() {
        cancelled.set(true);
    }

    /**
     * @param ctx      used to open the content URI and to query its display name
     * @param uri      archive chosen by the user
     * @param baseDir  root that holds soc/ cs/ cop/
     * @param cb       progress sink, always called on the calling thread
     */
    void run(Context ctx, Uri uri, File baseDir, Callback cb) {
        try {
            doImport(ctx, uri, baseDir, cb);
        } catch (OutOfSpaceException e) {
            cb.onFailed(e.getMessage(), e);
        } catch (Exception e) {
            cb.onFailed(String.valueOf(e.getMessage()), e);
        }
    }

    private static final class OutOfSpaceException extends IOException {
        OutOfSpaceException(String m) {
            super(m);
        }
    }

    private void doImport(Context ctx, Uri uri, File baseDir, Callback cb) throws Exception {
        final String zipName = displayName(ctx, uri);
        if (!baseDir.exists() && !baseDir.mkdirs()) {
            throw new IOException("Cannot create " + baseDir.getAbsolutePath());
        }

        try (CentralDirZip zip = CentralDirZip.open(ctx, uri)) {
            final List<CentralDirZip.Entry> all = zip.entries();

            // The full name list is available before anything is decompressed,
            // so the layout question -- is the game under a soc/ cs/ cop/ folder
            // or at the archive root? -- is answered once, over every entry,
            // instead of being re-guessed per entry while a pass runs.
            final Map<CentralDirZip.Entry, String> mapped = new LinkedHashMap<>();
            for (CentralDirZip.Entry e : all) {
                final String rel = mapEntry(e.name, false);
                if (rel != null) {
                    mapped.put(e, rel);
                }
            }
            if (mapped.isEmpty()) {
                for (CentralDirZip.Entry e : all) {
                    final String rel = mapEntry(e.name, true);
                    if (rel != null) {
                        mapped.put(e, rel);
                    }
                }
            }

            final Result result = new Result();
            for (CentralDirZip.Entry e : all) {
                if (!mapped.containsKey(e) && !e.name.endsWith("/")) {
                    skipped(result, e.name);
                }
            }

            if (mapped.isEmpty()) {
                throw new IOException("No game archives found inside " + zipName
                        + ". Looked for a soc/, cs/ or cop/ folder, and for game content"
                        + " (gamedata/levels/resources/*.db) at the archive root."
                        + " First entries were: " + describe(all));
            }

            long totalBytes = 0;
            for (CentralDirZip.Entry e : mapped.keySet()) {
                totalBytes += Math.max(0L, e.size);
            }

            cb.onStart(zipName, (int) Math.min(Integer.MAX_VALUE, totalBytes));

            final long usable = baseDir.getUsableSpace();
            if (usable > 0 && totalBytes > usable) {
                throw new OutOfSpaceException(String.format(Locale.US,
                        "Not enough free space: need %.1f GB, have %.1f GB in %s",
                        totalBytes / 1073741824.0, usable / 1073741824.0,
                        baseDir.getAbsolutePath()));
            }

            long done = 0;

            for (Map.Entry<CentralDirZip.Entry, String> me : mapped.entrySet()) {
                if (cancelled.get()) {
                    return;
                }
                final CentralDirZip.Entry entry = me.getKey();
                final String rel = me.getValue();

                if (entry.name.endsWith("/")) {
                    continue;
                }

                final File target = new File(baseDir, rel.replace('/', File.separatorChar));
                final long expected = Math.max(0L, entry.size);

                // Resume support: an already-correct file is left alone.
                if (target.isFile() && expected > 0 && target.length() == expected) {
                    result.bytesSkipped += expected;
                    result.filesSkipped++;
                    done += expected;
                    cb.onProgress(rel, done, totalBytes);
                    continue;
                }

                final File parent = target.getParentFile();
                if (parent != null && !parent.exists() && !parent.mkdirs()) {
                    throw new IOException("Cannot create " + parent.getAbsolutePath());
                }

                // Write to a .part sibling and rename, so an interrupted
                // import never leaves a truncated .db that the engine would
                // happily mount and then crash on.
                final File tmp = new File(target.getAbsolutePath() + ".part");
                long written = 0;
                try {
                    try (InputStream in = zip.open(entry);
                         OutputStream out = new BufferedOutputStream(new FileOutputStream(tmp), BUFFER)) {
                        final byte[] buf = new byte[BUFFER];
                        int n;
                        while ((n = in.read(buf)) > 0) {
                            out.write(buf, 0, n);
                            written += n;
                            done += n;
                            // Report often enough to look alive, rarely enough
                            // not to flood the UI thread on a 4 GB archive.
                            if (written % (8L * 1024 * 1024) < BUFFER) {
                                cb.onProgress(rel, done, totalBytes);
                            }
                            if (cancelled.get()) {
                                break;
                            }
                        }
                    }
                } catch (Exception e) {
                    // One unreadable entry costs one file, not the import.
                    // Every other entry's offset is already known, so there is
                    // nothing to recover from and nothing to re-walk.
                    //noinspection ResultOfMethodCallIgnored
                    tmp.delete();
                    result.filesFailed++;
                    if (result.failedEntries.size() < 12) {
                        result.failedEntries.add(entry.name + " -- " + explain(e));
                    }
                    done += Math.max(0L, expected - written);
                    cb.onProgress(rel, done, totalBytes);
                    continue;
                }

                if (cancelled.get()) {
                    //noinspection ResultOfMethodCallIgnored
                    tmp.delete();
                    return;
                }
                if (expected > 0 && written != expected) {
                    //noinspection ResultOfMethodCallIgnored
                    tmp.delete();
                    result.filesFailed++;
                    if (result.failedEntries.size() < 12) {
                        result.failedEntries.add(rel + ": truncated (" + written + " of " + expected + " bytes)");
                    }
                    done += expected - written;
                    cb.onProgress(rel, done, totalBytes);
                    continue;
                }

                if (!tmp.renameTo(target)) {
                    //noinspection ResultOfMethodCallIgnored
                    tmp.delete();
                    throw new IOException("Cannot write " + target.getAbsolutePath());
                }
                result.filesWritten++;
                result.bytesWritten += written;
                final String mode = rel.substring(0, rel.indexOf('/'));
                Integer c = result.archivesPerGame.get(mode);
                result.archivesPerGame.put(mode, c == null ? 1 : c + 1);
                if (!result.games.contains(mode)) {
                    result.games.add(mode);
                }
                cb.onProgress(rel, done, totalBytes);
            }

            cb.onFinished(result);
        }
    }

    /**
     * zlib reports "invalid block type" for a broken compressed sequence without
     * saying where it was, which is the least actionable message a failed
     * import can produce. Naming the entry turns it into something the user can
     * act on, and the class distinguishes a corrupt archive from a full disk.
     */
    private static String explain(Exception e) {
        final String m = e.getMessage();
        if (e instanceof java.util.zip.ZipException) {
            return "corrupt archive (" + (m == null ? e.getClass().getSimpleName() : m) + ")";
        }
        if (e instanceof EOFException) {
            return "archive is truncated";
        }
        if (e instanceof IOException && m != null && m.contains("No space left")) {
            return "not enough free space";
        }
        return m == null ? e.getClass().getSimpleName() : m;
    }

    private static void skipped(Result r, String name) {
        r.filesJunk++;
        if (r.skippedSamples.size() < 12) {
            r.skippedSamples.add(name);
        }
    }

    /**
     * Maps "OpenXray/cop/levels/levels.db0" to "cop/levels/levels.db0".
     * Returns null when the entry is junk, escapes the target directory, or is
     * not inside a recognised game folder.
     */
    private static String mapEntry(String rawName) {
        return mapEntry(rawName, false);
    }

    /**
     * @param rootLevel when the archive stores the game at its own root rather
     *                  than inside a soc/ cs/ cop/ folder. Without this, a zip
     *                  that lays out gamedata.db0 and levels/ straight at the top
     *                  has no recognisable mode folder at all, every entry maps
     *                  to null, and the import reports success having written
     *                  nothing but the empty target folder -- which is exactly
     *                  what users described as "creates a folder, a couple of
     *                  files, and that's it".
     */
    private static String mapEntry(String rawName, boolean rootLevel) {
        if (rawName == null || rawName.isEmpty()) {
            return null;
        }
        String name = rawName.replace('\\', '/');
        final String[] parts = name.split("/");
        final List<String> clean = new ArrayList<>(parts.length);
        for (String p : parts) {
            if (p.isEmpty() || ".".equals(p)) {
                continue;
            }
            if ("..".equals(p)) {
                return null; // zip-slip
            }
            clean.add(p);
        }
        if (clean.isEmpty()) {
            return null;
        }

        int modeIdx = -1;
        for (int i = 0; i < clean.size() - 1; i++) {
            final String mapped = GAME_FOLDERS.get(clean.get(i).toLowerCase(Locale.US));
            if (mapped != null) {
                modeIdx = i;
                break;
            }
        }
        if (modeIdx < 0) {
            if (!rootLevel) {
                return null;
            }
            // No mode folder anywhere: treat the whole entry as belonging to the
            // game the user is importing into, minus the single top-level
            // wrapper directory some archives still add.
            return mapRootLevelEntry(clean, rawName);
        }

        final String mode = GAME_FOLDERS.get(clean.get(modeIdx).toLowerCase(Locale.US));
        final StringBuilder out = new StringBuilder(mode);
        for (int i = modeIdx + 1; i < clean.size(); i++) {
            final String part = clean.get(i);
            final String low = part.toLowerCase(Locale.US);
            if (i == modeIdx + 1 && isInSkipDirs(low)) {
                return null;
            }
            if (SKIP_FILES.equalsIgnoreCase(part)) {
                return null;
            }
            if (isSkippedExtension(low)) {
                return null;
            }
            out.append('/').append(part);
        }
        // Only "mode" itself (a folder entry) and "mode/x" survive; a bare
        // game folder carries no data.
        if (out.indexOf("/") < 0) {
            return null;
        }
        return out.toString();
    }

    /**
     * Archives vary in how many wrapper folders they carry. Some put the game
     * straight at the zip root ({@code gamedata.db0}, {@code levels/levels.db0}),
     * some wrap it once ({@code S.T.A.L.K.E.R./gamedata.db0}), some put a
     * release name on top of that. Walk the leading directories until one of
     * them looks like game content, then take everything from there down.
     */
    /**
     * Lists the first few entry names so a failed import says what the archive
     * actually looked like. Every "import did nothing" report so far has been
     * impossible to act on without this.
     */
    private static String describe(List<CentralDirZip.Entry> entries) {
        final StringBuilder sb = new StringBuilder();
        int n = 0;
        for (CentralDirZip.Entry e : entries) {
            if (n >= 8) {
                break;
            }
            if (n > 0) {
                sb.append(", ");
            }
            sb.append(e.name);
            ++n;
        }
        return sb.length() == 0 ? "(archive appears empty)" : sb.toString();
    }

    private static final java.util.Set<String> GAME_CONTENT_MARKERS =
            new java.util.HashSet<>(java.util.Arrays.asList(
                    "gamedata", "levels", "resources", "localization", "patches", "mp", "gamedata.db", "gamedata.db0"));

    private static String mapRootLevelEntry(List<String> clean, String rawName) {
        // Start at the first directory that actually names game content, so any
        // release-name folder above it is dropped.
        int start = -1;
        for (int i = 0; i < clean.size(); i++) {
            if (GAME_CONTENT_MARKERS.contains(clean.get(i).toLowerCase(Locale.US))) {
                start = i;
                break;
            }
        }
        if (start < 0) {
            // No content folder at all. This still covers gamedata.db0 sitting
            // next to the release name -- "S.T.A.L.K.E.R./gamedata.db0" -- which
            // is the single most important file in a SoC archive and must not be
            // dropped. Take the file itself, wrapper and all.
            final String last = clean.get(clean.size() - 1);
            if (last.indexOf('.') < 0) {
                return null;
            }
            start = clean.size() - 1;
        }
        if (start >= clean.size()) {
            return null;
        }
        final StringBuilder rel = new StringBuilder();
        for (int i = start; i < clean.size(); i++) {
            final String part = clean.get(i);
            final String low = part.toLowerCase(Locale.US);
            if (i == start && isInSkipDirs(low)) {
                return null;
            }
            if (SKIP_FILES.equalsIgnoreCase(part) || isSkippedExtension(low)) {
                return null;
            }
            if (rel.length() > 0) {
                rel.append('/');
            }
            rel.append(part);
        }
        return rel.length() == 0 ? null : rel.toString();
    }

    private static boolean isInSkipDirs(String lower) {
        for (String d : SKIP_DIRS.split(",")) {
            if (d.equals(lower)) {
                return true;
            }
        }
        return false;
    }

    private static boolean isSkippedExtension(String lower) {
        int dot = lower.lastIndexOf('.');
        if (dot < 0) {
            return false;
        }
        for (String e : SKIP_EXTS.split(",")) {
            if (e.equals(lower.substring(dot))) {
                return true;
            }
        }
        return false;
    }

    private static String displayName(Context ctx, Uri uri) {
        try (android.database.Cursor c = ctx.getContentResolver()
                .query(uri, new String[] { OpenableColumns.DISPLAY_NAME }, null, null, null)) {
            if (c != null && c.moveToFirst()) {
                final int i = c.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                if (i >= 0) {
                    final String n = c.getString(i);
                    if (n != null && !n.isEmpty()) {
                        return n;
                    }
                }
            }
        } catch (Exception ignored) {
        }
        final String last = uri.getLastPathSegment();
        return last != null ? last : "archive.zip";
    }


    /** Exposed for the launcher summary line. */
    static List<String> supportedGames() {
        return new ArrayList<>(GAME_FOLDERS.values());
    }
}