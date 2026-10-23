package org.monolith;

import android.Manifest;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;
import android.widget.Toast;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AlertDialog;
import androidx.core.app.ActivityCompat;
import androidx.core.content.ContextCompat;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.util.Arrays;

public class MonolithActivity extends SDLActivity {

    private static final int PERMISSION_REQUEST_CODE = 1001;
    private TouchOverlayView mTouchOverlay;

    private final Object mInitLock = new Object();
    private boolean mGameDataReady = false;
    private boolean mInitStarted = false;
    private View mLoadingOverlay;

    @Override
    protected String[] getLibraries() {
        // XR_MONOLITH_PORT: в монолитной сборке движок — одна библиотека
        // libxrEngine.so (xrEngine + xrGame + xrRender + xrAPI внутри неё).
        // Список от openxray-порта (xrAPI/xrRender_GL/xrGame отдельными .so)
        // здесь не существует — грузить их нельзя, будет UnsatisfiedLinkError.
        // Движок openxray (libxrEngine_oxr.so) грузится внутри libmain.so
        // через dlopen — в этом списке его быть не должно.
        return new String[] {
            "c++_shared",
            "SDL2",
            "openal",
            "xrCore",
            "xrEngine",
            "main"
        };
    }

    @Override
    public void loadLibraries() {
        Intent intent = getIntent();
        String backend = (intent != null && intent.hasExtra("extra_render_backend"))
            ? intent.getStringExtra("extra_render_backend")
            : "native";

        if ("angle_vulkan".equalsIgnoreCase(backend) || "angle_gles".equalsIgnoreCase(backend)) {
            AppLog.i("Libraries", "Preloading ANGLE native libraries for " + backend + "...");
            try {
                org.libsdl.app.SDL.loadLibrary("EGL_angle", this);
                AppLog.i("Libraries", "  -> Preloaded libEGL_angle.so successfully");
            } catch (Throwable t) {
                AppLog.w("Libraries", "  -> Note: libEGL_angle.so preload: " + t.getMessage());
            }
            try {
                org.libsdl.app.SDL.loadLibrary("GLESv2_angle", this);
                AppLog.i("Libraries", "  -> Preloaded libGLESv2_angle.so successfully");
            } catch (Throwable t) {
                AppLog.w("Libraries", "  -> Note: libGLESv2_angle.so preload: " + t.getMessage());
            }
        }

        String[] libs = getLibraries();
        AppLog.i("Libraries", "Starting native library loading (" + libs.length + " libraries)...");

        for (int i = 0; i < libs.length; i++) {
            String lib = libs[i];
            AppLog.i("Libraries", "[" + (i + 1) + "/" + libs.length + "] Loading library: " + lib);
            try {
                org.libsdl.app.SDL.loadLibrary(lib, this);
                AppLog.i("Libraries", "  -> SUCCESS: " + lib);
            } catch (UnsatisfiedLinkError e) {
                AppLog.e("Libraries", "  -> FATAL: UnsatisfiedLinkError loading " + lib + ": " + e.getMessage(), e);
                AppLog.flush();
                throw e;
            } catch (Throwable t) {
                AppLog.e("Libraries", "  -> FATAL: Error loading " + lib + ": " + t.getMessage(), t);
                AppLog.flush();
                throw new RuntimeException("Failed to load native library: " + lib, t);
            }
        }
        AppLog.i("Libraries", "All native libraries loaded successfully.");
    }

    @Override
    protected String[] getArguments() {
        Intent intent = getIntent();
        if (intent != null && intent.hasExtra("extra_args")) {
            String argsStr = intent.getStringExtra("extra_args");
            if (argsStr != null && !argsStr.trim().isEmpty()) {
                java.util.List<String> list = new java.util.ArrayList<>();
                java.util.regex.Matcher m = java.util.regex.Pattern.compile("([^\"\\s]+|\"[^\"]*\")").matcher(argsStr.trim());
                while (m.find()) {
                    String match = m.group(1);
                    if (match.startsWith("\"") && match.endsWith("\"") && match.length() >= 2) {
                        match = match.substring(1, match.length() - 1);
                    }
                    list.add(match);
                }
                if (!list.isEmpty()) {
                    return list.toArray(new String[0]);
                }
            }
        }
        // STALKER Anomaly runs on the Call of Pripyat engine, which is what this
        // build is: no -soc/-cs/-cop flag is emitted or accepted.
        return new String[] {
            "-rgl",
            // There is no logo.bmp next to fsgame.ltx on Android, so ShowSplash()
            // would only log "Couldn't create surface from image" and exit again.
            "-nosplash",
            "-force_flushlog"
        };
    }

    @Override
    public void setOrientationBis(int w, int h, boolean resizable, String hint) {
        setRequestedOrientation(android.content.pm.ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            android.view.WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = android.view.WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_FULLSCREEN | android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        Intent intent = getIntent();
        String path = (intent != null && intent.hasExtra("extra_game_path")) 
            ? intent.getStringExtra("extra_game_path") 
            : null;
        AppLog.init(this, path);
        AppLog.i("Activity", "MonolithActivity onCreate started");

        String[] args = getArguments();
        AppLog.i("Activity", "Launch arguments: " + Arrays.toString(args));

        String renderBackend = (intent != null && intent.hasExtra("extra_render_backend"))
            ? intent.getStringExtra("extra_render_backend")
            : "native";
        AppLog.i("Activity", "Selected render backend: " + renderBackend);
        configureRenderBackend(renderBackend);

        super.onCreate(savedInstanceState);

        hideSystemUI();
        checkAndRequestPermissions();
        startGameDirectoriesAsync();
        setupTouchControls();

        AppLog.i("Activity", "MonolithActivity onCreate finished successfully");
    }

    private String findNativeLib(String libName) {
        try {
            String appLibDir = getApplicationInfo().nativeLibraryDir;
            if (appLibDir != null) {
                File f = new File(appLibDir, libName);
                if (f.exists()) {
                    AppLog.i("RenderBackend", "Found " + libName + " in app nativeLibraryDir: " + f.getAbsolutePath());
                    return f.getAbsolutePath();
                }
            }
        } catch (Exception ignored) {}

        String[] systemDirs = {
            "/apex/com.android.angle/lib64",
            "/system/lib64/egl",
            "/vendor/lib64/egl"
        };
        for (String dir : systemDirs) {
            File f = new File(dir, libName);
            if (f.exists()) {
                AppLog.i("RenderBackend", "Found " + libName + " in system path: " + f.getAbsolutePath());
                return f.getAbsolutePath();
            }
        }
        return null;
    }

    private void configureRenderBackend(String backend) {
        if ("angle_vulkan".equalsIgnoreCase(backend) || "angle_gles".equalsIgnoreCase(backend)) {
            // NOTE: valid ANGLE_DEFAULT_PLATFORM values are vulkan/gl/d3d11/metal/null.
            // On Android, "gl" selects the native OpenGL ES backend (EGL_PLATFORM_ANGLE_TYPE_OPENGLES_ANGLE).
            String platform = "angle_vulkan".equalsIgnoreCase(backend) ? "vulkan" : "gl";
            AppLog.i("RenderBackend", ">>> Configuring ANGLE (" + platform + " backend) <<<");

            String eglPath = findNativeLib("libEGL_angle.so");
            String glesPath = findNativeLib("libGLESv2_angle.so");

            if (eglPath != null && glesPath != null) {
                try {
                    android.system.Os.setenv("SDL_VIDEO_EGL_DRIVER", eglPath, true);
                    android.system.Os.setenv("SDL_VIDEO_GL_DRIVER", glesPath, true);
                    android.system.Os.setenv("ANGLE_DEFAULT_PLATFORM", platform, true);
                    AppLog.i("RenderBackend", "Environment configured for ANGLE: EGL=" + eglPath + ", GLES=" + glesPath + ", PLATFORM=" + platform);
                } catch (Exception e) {
                    AppLog.e("RenderBackend", "Failed to set environment variables for ANGLE: " + e.getMessage(), e);
                }
            } else {
                AppLog.e("RenderBackend", "ANGLE libraries (libEGL_angle.so / libGLESv2_angle.so) not found in APK or system! Falling back to Native OpenGLES.");
                runOnUiThread(() -> Toast.makeText(this, "ANGLE libraries not found in APK. Using Native OpenGLES.", Toast.LENGTH_LONG).show());
                try {
                    android.system.Os.unsetenv("SDL_VIDEO_EGL_DRIVER");
                    android.system.Os.unsetenv("SDL_VIDEO_GL_DRIVER");
                    android.system.Os.unsetenv("ANGLE_DEFAULT_PLATFORM");
                } catch (Exception ignored) {}
            }
        } else {
            AppLog.i("RenderBackend", ">>> Using Native OpenGLES backend (system driver) <<<");
            try {
                android.system.Os.unsetenv("SDL_VIDEO_EGL_DRIVER");
                android.system.Os.unsetenv("SDL_VIDEO_GL_DRIVER");
                android.system.Os.unsetenv("ANGLE_DEFAULT_PLATFORM");
            } catch (Exception ignored) {}
        }
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            hideSystemUI();
        }
    }

    @Override
    protected void onResume() {
        AppLog.i("Activity", "MonolithActivity onResume");
        super.onResume();
        hideSystemUI();
    }

    public void hideSystemUI() {
      // XR_MONOLITH_PORT: метод зовёт SDL (setWindowStyle), а SDL-поверхность
      // на раннем этапе (onCreate) ещё не создана -> NPE. Поэтому весь
      // метод под try/catch.
      try {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            android.view.Window window = getWindow();
            // XR_MONOLITH_PORT: getWindowInsetsController() бросает NPE, если
            // DecorView ещё не создан (вызов из onCreate слишком рано).
            try {
                if (window != null && window.getDecorView() != null) {
                    window.setDecorFitsSystemWindows(false);
                    android.view.WindowInsetsController controller = window.getInsetsController();
                    if (controller != null) {
                        controller.hide(android.view.WindowInsets.Type.statusBars() | android.view.WindowInsets.Type.navigationBars());
                        controller.setSystemBarsBehavior(android.view.WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                    }
                }
            } catch (Throwable t) {
                AppLog.i("Activity", "hideSystemUI: window not ready (" + t + ")");
            }
        } else if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.KITKAT) {
            View decorView = getWindow().getDecorView();
            decorView.setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_FULLSCREEN
            );
        }
        getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_FULLSCREEN);
        getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_FORCE_NOT_FULLSCREEN);
        setWindowStyle(true);
      } catch (Throwable t) {
        AppLog.i("Activity", "hideSystemUI: " + t);
      }
    }

    @Override
    protected void onPause() {
        AppLog.i("Activity", "MonolithActivity onPause");
        super.onPause();
    }

    @Override
    protected void onDestroy() {
        AppLog.i("Activity", "MonolithActivity onDestroy");
        // The engine frame thread can still be mid-flight and will call back into
        // onNativeUiDialogMode; drop the reference so that lands on null instead
        // of posting to a detached view.
        sTouchOverlay = null;
        super.onDestroy();
        AppLog.close();
    }

    private void checkAndRequestPermissions() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            if (!Environment.isExternalStorageManager()) {
                AppLog.w("Permissions", "MANAGE_EXTERNAL_STORAGE not granted, opening settings...");
                try {
                    Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
                    intent.setData(Uri.parse("package:" + getPackageName()));
                    startActivity(intent);
                } catch (Exception e) {
                    Intent intent = new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION);
                    startActivity(intent);
                }
            } else {
                AppLog.i("Permissions", "MANAGE_EXTERNAL_STORAGE is granted.");
            }
        } else {
            // Android 7.0 (API 24) to Android 10
            if (ContextCompat.checkSelfPermission(this, Manifest.permission.WRITE_EXTERNAL_STORAGE)
                    != PackageManager.PERMISSION_GRANTED) {
                AppLog.w("Permissions", "Requesting READ/WRITE_EXTERNAL_STORAGE permissions...");
                ActivityCompat.requestPermissions(this, new String[] {
                    Manifest.permission.READ_EXTERNAL_STORAGE,
                    Manifest.permission.WRITE_EXTERNAL_STORAGE
                }, PERMISSION_REQUEST_CODE);
            } else {
                AppLog.i("Permissions", "WRITE_EXTERNAL_STORAGE is granted.");
            }
        }
    }

    @Override
    protected boolean isNativeStartReady() {
        synchronized (mInitLock) {
            return mGameDataReady;
        }
    }

    // Runs the first-run setup (asset extraction etc.) off the main thread so
    // the UI stays responsive. On OEM ROMs with aggressive watchdog/ANR
    // monitoring (e.g. MIUI) blocking the main thread for several seconds in
    // onCreate() was reported as a hang and the app got killed.
    private void startGameDirectoriesAsync() {
        synchronized (mInitLock) {
            if (mInitStarted) {
                return;
            }
            mInitStarted = true;
        }
        showLoadingOverlay();
        AppLog.i("Activity", "Preparing game data on background thread...");
        new Thread(() -> {
            try {
                createGameDirectories();
            } finally {
                synchronized (mInitLock) {
                    mGameDataReady = true;
                }
                runOnUiThread(this::completeGameInit);
            }
        }, "GameDataInitThread").start();
    }

    private void completeGameInit() {
        if (isFinishing() || isDestroyed()) {
            return;
        }
        hideLoadingOverlay();
        AppLog.i("Activity", "Game data ready, starting engine.");
        SDLActivity.handleNativeState();
    }

    private void showLoadingOverlay() {
        if (mLoadingOverlay != null || mLayout == null) {
            return;
        }
        FrameLayout overlay = new FrameLayout(this);
        overlay.setBackgroundColor(0xFF000000);

        LinearLayout content = new LinearLayout(this);
        content.setOrientation(LinearLayout.VERTICAL);
        content.setGravity(Gravity.CENTER);

        ProgressBar spinner = new ProgressBar(this);
        LinearLayout.LayoutParams spinnerLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT);
        content.addView(spinner, spinnerLp);

        TextView text = new TextView(this);
        text.setText("Preparing game data...");
        text.setTextColor(0xFFFFFFFF);
        text.setTextSize(16);
        LinearLayout.LayoutParams textLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT);
        textLp.topMargin = (int) (16 * getResources().getDisplayMetrics().density);
        content.addView(text, textLp);

        overlay.addView(content, new FrameLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.MATCH_PARENT));
        mLayout.addView(overlay, new FrameLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.MATCH_PARENT));
        overlay.bringToFront();
        mLoadingOverlay = overlay;
    }

    private void hideLoadingOverlay() {
        if (mLoadingOverlay != null) {
            ViewGroup parent = (ViewGroup) mLoadingOverlay.getParent();
            if (parent != null) {
                parent.removeView(mLoadingOverlay);
            }
            mLoadingOverlay = null;
        }
    }

    private void createGameDirectories() {
        try {
            Intent intent = getIntent();
            String path = (intent != null && intent.hasExtra("extra_game_path")) 
                ? intent.getStringExtra("extra_game_path") 
                : null;
            File dir = (path != null && !path.trim().isEmpty())
                ? new File(path.trim())
                : new File(Environment.getExternalStorageDirectory(), "Anomaly");

            AppLog.i("FileSystem", "Target game directory: " + dir.getAbsolutePath());
            if (!dir.exists()) {
                boolean created = dir.mkdirs();
                AppLog.i("FileSystem", "Created target directory: " + created);
            }
            // Single game: STALKER Anomaly. The APK ships one overlay,
            // res/anomaly/*, which is extracted into the game folder.
            String resBase = "anomaly";
            AppLog.i("FileSystem", "Res source folder: " + resBase);

            String[] gamedataAssets = null;
            try {
                gamedataAssets = getAssets().list(resBase + "/gamedata");
            } catch (Exception e) {
                AppLog.w("FileSystem", "Res folder missing in APK: " + resBase);
            }
            // A ZIP import drops the distribution's own gamedata/ tree into the
            // game folder, including older copies of the Monolith overlay. The
            // APK overlay is the one this build was tested with, so after an
            // import it overwrites those instead of leaving the stale ones in
            // place. Files the overlay does not ship are left alone, so loose
            // mod files still work.
            final boolean forceOverlay = consumeForceOverlayFlag();
            if (gamedataAssets != null && gamedataAssets.length > 0) {
                AppLog.i("FileSystem", "Extracting assets to: " + new File(dir, "gamedata").getAbsolutePath()
                        + (forceOverlay ? " (forced refresh after import)" : ""));
                final int texturesWritten =
                        extractAssetFolder(resBase + "/gamedata", new File(dir, "gamedata"), forceOverlay);
                if (texturesWritten > 0) {
                    // The overlay brought texture sources the conversion has not
                    // seen yet: convert them on the next start (the preparation
                    // skips everything that is converted already).
                    TextureCache.invalidate(dir);
                }
            } else {
                AppLog.i("FileSystem", "No gamedata in APK assets, using external gamedata.");
            }
            File targetFsgame = new File(dir, "fsgame.ltx");
            installFsgameConfig(resBase, targetFsgame);
            AppLog.i("FileSystem", "Asset check finished.");
            verifyOverlayScripts(dir, resBase, forceOverlay);
        } catch (Exception e) {
            AppLog.e("FileSystem", "Error creating game directories / extracting assets: " + e.getMessage(), e);
        }
    }

    // The engine mounts game archives (.db) only for the directories listed in
    // fsgame.ltx. A stale or retail fsgame.ltx has no $arch_dir* entries, so the
    // engine ends up with "0 archives" and exits with "Cannot find file
    // system.ltx" while every log still looks healthy. Always install the
    // bundled config, keeping one backup of a previously used file.
    private void installFsgameConfig(String resBase, File targetFsgame) {
        try {
            byte[] bundled;
            try (java.io.InputStream in = getAssets().open(resBase + "/fsgame.ltx")) {
                bundled = readAll(in);
            }
            if (bundled == null || bundled.length == 0) {
                AppLog.w("FileSystem", "Bundled fsgame.ltx missing for " + resBase + ", keeping the existing one.");
                return;
            }

            if (targetFsgame.exists()) {
                byte[] current = readFile(targetFsgame);
                if (Arrays.equals(bundled, current)) {
                    AppLog.i("FileSystem", "fsgame.ltx is up to date (" + bundled.length + " bytes).");
                    return;
                }
                File backup = new File(targetFsgame.getParentFile(), "fsgame.ltx.user.bak");
                if (!backup.exists()) {
                    try (java.io.OutputStream out = new java.io.FileOutputStream(backup)) {
                        out.write(current);
                    }
                    AppLog.i("FileSystem", "Previous fsgame.ltx (" + (current == null ? 0 : current.length)
                            + " bytes) backed up as fsgame.ltx.user.bak");
                }
            }

            try (java.io.OutputStream out = new java.io.FileOutputStream(targetFsgame)) {
                out.write(bundled);
            }
            String text = new String(bundled, java.nio.charset.StandardCharsets.UTF_8);
            if (!text.contains("$arch_dir$")) {
                AppLog.w("FileSystem", "Bundled fsgame.ltx has no $arch_dir$ entry, game archives may not load.");
            }
            AppLog.i("FileSystem", "Installed bundled fsgame.ltx (" + bundled.length + " bytes).");
        } catch (Exception e) {
            AppLog.e("FileSystem", "Could not install fsgame.ltx: " + e.getMessage(), e);
        }
    }

    private static byte[] readAll(java.io.InputStream in) throws java.io.IOException {
        if (in == null) {
            return null;
        }
        java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
        byte[] buffer = new byte[8192];
        int read;
        while ((read = in.read(buffer)) != -1) {
            out.write(buffer, 0, read);
        }
        return out.toByteArray();
    }

    private static byte[] readFile(File file) {
        if (!file.exists()) {
            return null;
        }
        try (java.io.FileInputStream in = new java.io.FileInputStream(file)) {
            return readAll(in);
        } catch (Exception e) {
            return null;
        }
    }

    // @param force overwrite files that already exist on disk. The APK overlay is
    //        the version this build was tested against, so it must win over a
    //        copy that came from an imported distribution zip (or from a
    //        previous APK) -- a stale monolith.ltx or ui_*.xml silently
    //        reverts Monolith fixes. Files the overlay does not ship are never
    //        touched, so loose mod files under gamedata/ keep working.
    // @return number of texture files that were actually written.
    private int extractAssetFolder(String assetPath, File targetDir) {
        return extractAssetFolder(assetPath, targetDir, false);
    }

    private int extractAssetFolder(String assetPath, File targetDir, boolean force) {
        int texturesWritten = 0;
        try {
            String[] files = getAssets().list(assetPath);
            if (files == null || files.length == 0) {
                if (!targetDir.getParentFile().exists()) {
                    targetDir.getParentFile().mkdirs();
                }
                boolean shouldExtract = force
                        || !targetDir.exists() || targetDir.length() == 0
                        || targetDir.getName().endsWith(".script")
                        || targetDir.getName().endsWith(".vs")
                        || targetDir.getName().endsWith(".ps")
                        || targetDir.getName().endsWith(".s")
                        || targetDir.getName().endsWith(".h");
                if (shouldExtract) {
                    try (java.io.InputStream in = getAssets().open(assetPath);
                         java.io.OutputStream out = new java.io.FileOutputStream(targetDir)) {
                        byte[] buffer = new byte[8192];
                        int read;
                        while ((read = in.read(buffer)) != -1) {
                            out.write(buffer, 0, read);
                        }
                    }
                    if (TextureCache.isTextureFile(targetDir.getName())) {
                        texturesWritten++;
                    }
                }
            } else {
                if (!targetDir.exists()) {
                    targetDir.mkdirs();
                }
                for (String file : files) {
                    texturesWritten += extractAssetFolder(assetPath + "/" + file, new File(targetDir, file), force);
                }
            }
        } catch (Exception e) {
            AppLog.e("FileSystem", "extractAssetFolder error for " + assetPath + ": " + e.getMessage(), e);
        }
        return texturesWritten;
    }

    // Sanity-check that the Monolith-specific overlay scripts/configs of the
    // game are actually on disk before starting the engine.
    // A missing script folder (e.g. a stale manual sync) makes the engine
    // fall back into a broken state — doors with Lua on_use silently fail,
    // touch UI callbacks disappear, etc. So detect it and re-extract.
    private void verifyOverlayScripts(File gameDir, String resBase, boolean forceOverlay) {
        // CoP-based (Anomaly) required-script set.
        String[] requiredScripts = new String[] { "_g.script", "ui_main_menu.script",
                                                  "xr_s.script", "xr_logic.script" };
        File scriptsDir = new File(new File(gameDir, "gamedata"), "scripts");
        java.util.List<String> missing = new java.util.ArrayList<>();
        if (!scriptsDir.isDirectory()) {
            missing.add("gamedata/scripts (folder missing)");
        } else {
            for (String name : requiredScripts) {
                File f = new File(scriptsDir, name);
                if (!f.isFile() || f.length() == 0) {
                    missing.add("gamedata/scripts/" + name);
                }
            }
        }
        // Anomaly keeps its configs in gamedata/configs (Call of Pripyat layout).
        File configDir = new File(new File(gameDir, "gamedata"), "configs");
        File monolithLtx = new File(configDir, "monolith.ltx");
        if (!monolithLtx.isFile() || monolithLtx.length() == 0) {
            missing.add("gamedata/" + configDir.getName() + "/monolith.ltx");
        }

        if (!missing.isEmpty()) {
            AppLog.w("FileSystem", "Overlay scripts missing: " + missing
                    + " — re-extracting from APK assets.");
            try {
                extractAssetFolder(resBase + "/gamedata", new File(gameDir, "gamedata"), forceOverlay);
            } catch (Exception e) {
                AppLog.e("FileSystem", "Failed to re-extract overlay: " + e.getMessage(), e);
            }
        } else {
            int count = scriptsDir.list() != null ? scriptsDir.list().length : 0;
            AppLog.i("FileSystem", "Overlay scripts check OK: " + count
                    + " script files present in " + scriptsDir.getAbsolutePath());
        }
    }

    private static final String PREFS = "monolith_launcher_prefs";
    private static final String KEY_FORCE_OVERLAY = "force_overlay_refresh";

    /**
     * The launcher sets this after a ZIP import, because the unpacked tree
     * carries the distribution's own gamedata/ overlay. Reading it consumes it,
     * so the refresh happens exactly once per import instead of rewriting the
     * overlay on every single start.
     */
    private boolean consumeForceOverlayFlag() {
        try {
            android.content.SharedPreferences p =
                    getSharedPreferences(PREFS, android.content.Context.MODE_PRIVATE);
            if (!p.getBoolean(KEY_FORCE_OVERLAY, false)) {
                return false;
            }
            p.edit().putBoolean(KEY_FORCE_OVERLAY, false).apply();
            return true;
        } catch (Exception e) {
            return false;
        }
    }

    private void setupTouchControls() {
        if (mLayout == null) {
            AppLog.w("TouchControls", "mLayout is null, cannot setup touch overlay");
            return;
        }

        mTouchOverlay = new TouchOverlayView(this);
        sTouchOverlay = mTouchOverlay;

        Intent intent = getIntent();
        if (intent != null) {
            float opacity = intent.getFloatExtra("extra_touch_opacity", 0.6f);
            float scale = intent.getFloatExtra("extra_touch_scale", 1.0f);
            float sens = intent.getFloatExtra("extra_look_sensitivity", 1.0f);

            AppLog.i("TouchControls", "Touch controls params: opacity=" + opacity + ", scale=" + scale + ", sens=" + sens);
            // Кнопка детектора артефактов — только CoP и Clear Sky.
            String mode = intent.getStringExtra("extra_game_mode");
            boolean detector = "cop".equals(mode) || "cs".equals(mode);
            AppLog.i("TouchControls", "Detector button enabled: " + detector + " (mode=" + mode + ")");
            mTouchOverlay.setDetectorEnabled(detector);
            mTouchOverlay.setOverlayAlpha(opacity);
            mTouchOverlay.setControlsScale(scale);
            mTouchOverlay.setLookSensitivity(sens);
        }

        android.widget.RelativeLayout.LayoutParams params = new android.widget.RelativeLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.MATCH_PARENT
        );
        mLayout.addView(mTouchOverlay, params);
        AppLog.i("TouchControls", "Touch overlay added to layout.");
    }

    /**
     * Called from native code when a modal UI dialog opens or closes.
     *
     * <p>Deliberately static and on the activity, not the view: the engine pushes
     * this from CUIGameCustom::OnFrame and CMainMenu::Activate (src/xrGame/
     * ui_touch_bridge.cpp) through a cached jclass and a static method id, so it
     * has no instance to work from and allocating one per call would be wrong.
     *
     * <p>Hopping to the UI thread matters -- this arrives on the SDL frame
     * thread, and the overlay mutates view state.
     */
    public static void onNativeUiDialogMode(final boolean open) {
        AppLog.i("TouchControls", "Engine reports UI dialog " + (open ? "OPEN" : "CLOSED"));
        final TouchOverlayView overlay = sTouchOverlay;
        if (overlay == null) return;
        overlay.post(() -> {
            if (sTouchOverlay == overlay) {
                overlay.setUiDialogMode(open);
            }
        });
    }

    /**
     * The live overlay, for the static entry point above.
     *
     * <p>Kept as a static weak-ish reference rather than reached through a static
     * Activity, because the activity outlives some frames of teardown and a stale
     * one would post onto a dead view. Cleared in onDestroy.
     */
    private static TouchOverlayView sTouchOverlay;

    @Override
    public void onRequestPermissionsResult(int requestCode, @NonNull String[] permissions, @NonNull int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode == PERMISSION_REQUEST_CODE) {
            if (grantResults.length > 0 && grantResults[0] == PackageManager.PERMISSION_GRANTED) {
                AppLog.i("Permissions", "Storage permission granted by user.");
                startGameDirectoriesAsync();
            } else {
                AppLog.w("Permissions", "Storage permission DENIED by user.");
                Toast.makeText(this, "Storage permission is required to load S.T.A.L.K.E.R. game files", Toast.LENGTH_LONG).show();
            }
        }
    }
}
