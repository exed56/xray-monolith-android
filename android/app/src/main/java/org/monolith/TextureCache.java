package org.monolith;

import java.io.File;
import java.util.Arrays;
import java.util.List;
import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Access to the texture preparation marker (texcache.info).
 *
 * The marker is written by the on-device conversion (src/utils/texprep/) into
 * the game folder and tells the launcher that this installation was converted
 * already.
 *
 * The class is shared between the launcher (status line, start gate) and the
 * game activity (drops the marker when the APK overlay writes textures the
 * marker knows nothing about).
 */
final class TextureCache {
    /** Marker file name; see src/utils/texprep/texprep.cpp. */
    static final String MARKER_NAME = "texcache.info";
    /** Scheme / format the current conversion writes; older markers are ignored. */
    private static final String MARKER_SCHEMA = "schema=1";
    private static final String MARKER_FORMAT = "format=astc";
    private static final Pattern CONVERTED_PATTERN = Pattern.compile("converted=(\\d+)");

    private TextureCache() {
    }

    /** Short summary for the launcher status line. */
    static String describe(File gameDir) {
        File marker = new File(gameDir, MARKER_NAME);
        if (!marker.isFile()) {
            return " · textures: not converted yet (done on start)";
        }
        String text = AppLog.readTextFile(marker);
        if (text != null) {
            Matcher m = CONVERTED_PATTERN.matcher(text);
            if (m.find()) {
                return " · textures: " + m.group(1) + " converted";
            }
        }
        return " · textures: converted";
    }

    /**
     * True when the textures have to be prepared (again) before the game may
     * start: the marker is missing (fresh install), was written by an older
     * build, or the game data changed after the conversion (new files in
     * mods/ or patches/, replaced archives).
     */
    static boolean needsPreparation(File gameDir) {
        File marker = new File(gameDir, MARKER_NAME);
        if (!marker.isFile()) {
            return true;
        }

        String text = AppLog.readTextFile(marker);
        if (text == null || !text.contains(MARKER_SCHEMA) || !text.contains(MARKER_FORMAT)) {
            return true; // written by another build or scheme
        }

        // Mods and patches are mounted on top of the game data, so anything
        // newer than the marker can bring new textures with it. Directory
        // timestamps change when their contents change...
        long markerTime = marker.lastModified();
        for (String name : new String[] { "mods", "patches" }) {
            File dir = new File(gameDir, name);
            if (dir.isDirectory() && dir.lastModified() > markerTime + 2000L) {
                return true;
            }

            // ...but replacing an archive in place only updates its own
            // timestamp, so the entries are checked as well. The engine mounts
            // archives from the top level of these folders only
            // ($arch_dir_mods$/$arch_dir_patches$ are scanned without
            // recursion), so this is all there is to look at.
            File[] entries = dir.listFiles();
            if (entries == null) {
                continue;
            }
            for (File entry : entries) {
                if (entry.lastModified() > markerTime + 2000L) {
                    return true;
                }
            }
        }

        // The game archives themselves can be replaced too (a ZIP import, a
        // manual copy). Their textures are different then, and so are the
        // containers built from the old data, so the preparation has to look
        // at them again. The marker is written after a run, which keeps the
        // archives older than it and this check from firing in a loop.
        for (File archive : AppLog.collectDatabaseArchives(gameDir)) {
            if (archive.lastModified() > markerTime + 2000L) {
                return true;
            }
        }
        return false;
    }

    /** Drop the markers of all games of this installation. */
    static void invalidate(File baseDir, List<String> games) {
        List<String> modes = games != null && !games.isEmpty()
                ? games
                : Arrays.asList("soc", "cs", "cop");
        for (String mode : modes) {
            invalidate(new File(baseDir, mode));
        }
    }

    /**
     * Drop the marker of one game folder: the next start converts again (files
     * that are there already are skipped, so this is cheap but never wrong).
     */
    static void invalidate(File gameDir) {
        File marker = new File(gameDir, MARKER_NAME);
        if (marker.isFile() && marker.delete()) {
            AppLog.i("TextureCache", "Marker removed: " + marker.getAbsolutePath());
        }
    }

    /** The overlay can ship texture sources; those are converted on next start. */
    static boolean isTextureFile(String name) {
        if (name == null) {
            return false;
        }
        String lower = name.toLowerCase(Locale.US);
        return lower.endsWith(".dds") || lower.endsWith(".tga") || lower.endsWith(".png")
                || lower.endsWith(".bmp") || lower.endsWith(".jpg") || lower.endsWith(".jpeg");
    }
}
