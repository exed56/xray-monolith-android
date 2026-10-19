package org.monolith;

/**
 * On-device texture preparation.
 *
 * Converts the game's DDS textures into ASTC containers (libtexprep.so) so the
 * GLES renderer can upload them as they are instead of decoding DXT data on the
 * CPU. The conversion is driven by {@link TexPrepActivity} right before the game
 * starts and is resumable: textures that were already converted are skipped, so
 * a cancelled or interrupted run can simply be started again.
 *
 * The matching native side is src/utils/texprep/ (texprep.h documents the
 * pipeline; tools/convert_gamedata.py is the desktop equivalent).
 */
public final class TexPrepper {

    private TexPrepper() {}

    /** Conversion results; mirrored by texprep::Status in texprep.h. */
    public static final int RESULT_SUCCESS = 0;
    public static final int RESULT_ERROR = 1;
    public static final int RESULT_CANCELLED = 2;
    /** The game has never been started (or imported): no fsgame.ltx yet. */
    public static final int RESULT_NOT_INSTALLED = 3;

    /** Progress sink, implemented by the activity that started the run. */
    public interface Progress {
        /** Called from the native preparation thread. */
        void onProgress(int done, int total, String currentTexture);

        /** Called from the native preparation thread. */
        boolean isCancelled();
    }

    /**
     * Converts every texture of the game installed in {@code gameDir}. Blocking,
     * so it must be called from a background thread; it reports progress through
     * {@code progress} until it returns one of the RESULT_* constants.
     */
    public static native int nativePrepare(String gameDir, Progress progress);

    /** Loads libtexprep and, through it, the engine file system and astcenc. */
    public static void loadLibrary() {
        System.loadLibrary("texprep");
    }
}
