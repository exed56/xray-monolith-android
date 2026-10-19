package org.monolith;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Color;
import android.os.Bundle;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;

import java.io.File;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.FileOutputStream;

/**
 * Converts the game's textures into ASTC containers before the game starts.
 *
 * The activity runs in its own process (see AndroidManifest.xml): the
 * preparation library brings up the engine file system, converts the textures
 * and shuts the file system down again. Keeping that in a separate process
 * means the process the game later runs in never sees the temporary file
 * system state.
 *
 * Results:
 *   RESULT_OK         - textures are ready (or there was nothing to convert)
 *   RESULT_CANCELED   - the user stopped the run: do not start the game
 *   RESULT_FAILED     - the conversion did not finish; the game can still be
 *                       started, the renderer then decodes the .dds files
 */
public class TexPrepActivity extends Activity implements TexPrepper.Progress {
    private static final String TAG = "TexPrep";

    public static final String EXTRA_GAME_PATH = "extra_game_path";
    public static final String EXTRA_GAME_MODE = "extra_game_mode";

    /** The preparation did not complete; the game may still be started. */
    public static final int RESULT_FAILED = RESULT_FIRST_USER + 1;
    /** Detailed TexPrepper.RESULT_* value, for logs and for the launcher. */
    public static final String EXTRA_NATIVE_RESULT = "extra_native_result";

    private TextView mStatusText;
    private TextView mDetailText;
    private ProgressBar mProgressBar;
    private Button mCancelButton;

    private volatile boolean mCancelled;
    private boolean mFinished;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        buildUi();

        String gamePath = getIntent() != null ? getIntent().getStringExtra(EXTRA_GAME_PATH) : null;
        String gameMode = getIntent() != null ? getIntent().getStringExtra(EXTRA_GAME_MODE) : null;
        if (gamePath == null || gamePath.trim().isEmpty()) {
            Log.e(TAG, "No game path passed to the preparation activity");
            finishWith(RESULT_FAILED, TexPrepper.RESULT_ERROR);
            return;
        }

        startPreparation(new File(gamePath.trim()), gameMode);
    }

    private void buildUi() {
        final int padding = dp(24);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(Color.BLACK);
        root.setGravity(Gravity.CENTER_VERTICAL);
        root.setPadding(padding, padding, padding, padding);

        TextView title = new TextView(this);
        title.setText("Preparing textures");
        title.setTextColor(Color.WHITE);
        title.setTextSize(TypedValue.COMPLEX_UNIT_SP, 22);
        title.setGravity(Gravity.CENTER);
        root.addView(title);

        TextView description = new TextView(this);
        description.setText("Converting the game's textures to the format this device uses. "
                + "This happens once and can be cancelled: the next start continues where this run stopped.");
        description.setTextColor(Color.LTGRAY);
        description.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        description.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams descriptionParams =
                new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        descriptionParams.topMargin = dp(8);
        root.addView(description, descriptionParams);

        mProgressBar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        mProgressBar.setIndeterminate(true);
        LinearLayout.LayoutParams barParams =
                new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        barParams.topMargin = dp(20);
        root.addView(mProgressBar, barParams);

        mStatusText = new TextView(this);
        mStatusText.setText("Looking for game textures...");
        mStatusText.setTextColor(Color.WHITE);
        mStatusText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
        mStatusText.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams statusParams =
                new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        statusParams.topMargin = dp(10);
        root.addView(mStatusText, statusParams);

        mDetailText = new TextView(this);
        mDetailText.setTextColor(Color.GRAY);
        mDetailText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        mDetailText.setGravity(Gravity.CENTER);
        mDetailText.setSingleLine(true);
        mDetailText.setEllipsize(android.text.TextUtils.TruncateAt.MIDDLE);
        LinearLayout.LayoutParams detailParams =
                new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        detailParams.topMargin = dp(4);
        root.addView(mDetailText, detailParams);

        mCancelButton = new Button(this);
        mCancelButton.setText("Cancel");
        mCancelButton.setOnClickListener(v -> requestCancel());
        LinearLayout.LayoutParams buttonParams =
                new LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        buttonParams.topMargin = dp(20);
        buttonParams.gravity = Gravity.CENTER_HORIZONTAL;
        root.addView(mCancelButton, buttonParams);

        setContentView(root);
    }

    private void startPreparation(final File gameDir, final String gameMode) {
        Thread worker = new Thread(() -> {
            int result;
            try {
                ensureFsgameConfig(gameDir, gameMode);
                ensureLogDirectory(gameDir);
                TexPrepper.loadLibrary();
                result = TexPrepper.nativePrepare(gameDir.getAbsolutePath(), this);
            } catch (Throwable t) {
                Log.e(TAG, "Texture preparation failed", t);
                result = TexPrepper.RESULT_ERROR;
            }

            final int nativeResult = result;
            runOnUiThread(() -> finishWith(activityResultOf(nativeResult), nativeResult));
        }, "texprep");
        worker.start();
    }

    /**
     * The engine writes its log to "$logs$" (fsgame.ltx), i.e.
     * <gameDir>/_appdata_/logs/texprep_<user>.log. The folder belongs to the
     * game and normally appears on its first start -- but the preparation runs
     * before that, and a log file whose directory does not exist is dropped
     * silently, which would leave exactly the first run without diagnostics.
     */
    private void ensureLogDirectory(File gameDir) {
        File logs = new File(new File(gameDir, "_appdata_"), "logs");
        if (!logs.isDirectory()) {
            logs.mkdirs();
        }
    }

    private int activityResultOf(int nativeResult) {
        switch (nativeResult) {
        case TexPrepper.RESULT_SUCCESS:
            return RESULT_OK;
        case TexPrepper.RESULT_CANCELLED:
            return RESULT_CANCELED;
        default:
            return RESULT_FAILED;
        }
    }

    /**
     * The preparation needs fsgame.ltx next to the archives: it tells the file
     * system where the game data lives. It is normally installed by
     * MonolithActivity on the first game start, so a copy from the APK is
     * written here to make the very first start convert textures right away.
     */
    private void ensureFsgameConfig(File gameDir, String gameMode) {
        File target = new File(gameDir, "fsgame.ltx");
        if (target.isFile()) {
            return; // installed already, the engine side keeps it up to date
        }

        String resBase = "cop";
        if ("soc".equals(gameMode)) {
            resBase = "soc";
        } else if ("cs".equals(gameMode)) {
            String[] csAssets = null;
            try {
                csAssets = getAssets().list("cs");
            } catch (Exception ignored) {}
            resBase = csAssets != null && csAssets.length > 0 ? "cs" : "cop";
        }

        try (InputStream in = getAssets().open(resBase + "/fsgame.ltx");
             OutputStream out = new FileOutputStream(target)) {
            byte[] buffer = new byte[8192];
            int read;
            while ((read = in.read(buffer)) > 0) {
                out.write(buffer, 0, read);
            }
            Log.i(TAG, "Installed fsgame.ltx from res/" + resBase);
        } catch (Exception e) {
            Log.w(TAG, "Could not install fsgame.ltx from assets: " + e.getMessage());
        }
    }

    @Override
    public void onProgress(final int done, final int total, final String currentTexture) {
        runOnUiThread(() -> {
            if (mFinished) {
                return;
            }
            if (total <= 0) {
                mStatusText.setText("No textures to convert");
                return;
            }
            if (mProgressBar.isIndeterminate()) {
                mProgressBar.setIndeterminate(false);
                mProgressBar.setMax(total);
            }
            mProgressBar.setProgress(done);
            mStatusText.setText("Converting textures: " + done + " / " + total);
            mDetailText.setText(currentTexture != null ? currentTexture : "");
        });
    }

    @Override
    public boolean isCancelled() {
        return mCancelled;
    }

    @Override
    public void onBackPressed() {
        requestCancel();
    }

    private void requestCancel() {
        if (mCancelled || mFinished) {
            return;
        }
        mCancelled = true;
        mCancelButton.setEnabled(false);
        mStatusText.setText("Stopping...");
    }

    private void finishWith(int activityResult, int nativeResult) {
        if (mFinished) {
            return;
        }
        mFinished = true;

        Intent data = new Intent();
        data.putExtra(EXTRA_NATIVE_RESULT, nativeResult);
        setResult(activityResult, data);
        finish();
    }

    private int dp(int value) {
        return Math.round(getResources().getDisplayMetrics().density * value);
    }
}
