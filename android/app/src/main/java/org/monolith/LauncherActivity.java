package org.monolith;

import android.Manifest;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.View;
import android.util.DisplayMetrics;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.RadioButton;
import android.widget.SeekBar;
import android.widget.Spinner;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;
import android.widget.Toast;

import android.content.ClipData;
import android.content.ClipboardManager;
import androidx.annotation.NonNull;
import androidx.appcompat.app.AlertDialog;
import androidx.appcompat.app.AppCompatActivity;
import androidx.core.app.ActivityCompat;
import androidx.core.content.ContextCompat;

import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.File;
import java.io.FileReader;
import java.io.FileWriter;
import java.util.Locale;

public class LauncherActivity extends AppCompatActivity {

    static final String PREFS_NAME = "monolith_launcher_prefs";
    private static final int PERMISSION_REQUEST_CODE = 2001;
    private static final int BROWSE_FOLDER_REQUEST_CODE = 2002;
    private static final int IMPORT_ZIP_REQUEST_CODE = 2003;
    private static final int TEXTURE_PREP_REQUEST_CODE = 2004;
    private Button mBtnImportZip;
    private ZipImporter mZipImporter;
    private AlertDialog mImportProgressDialog;
    // Game intent waiting for the texture preparation to finish; started from
    // onActivityResult so the game never starts on half-converted textures.
    private Intent mPendingGameIntent;
    // Kept in the saved instance state: the system can restart the launcher
    // while the preparation runs in its own process, and the game still has to
    // be started (with the same "new game" choice) when the answer arrives.
    private boolean mPendingStartIsNewGame;
    private boolean mPendingStartAwaited;
    private static final String STATE_PREP_IS_NEW_GAME = "state_prep_is_new_game";
    private static final String STATE_PREP_AWAITED = "state_prep_awaited";

    private EditText mEditGamePath;
    private Button mBtnBrowsePath;
    private Button mBtnCheckPath;
    private Button mBtnViewLogs;
    private TextView mTextPathStatus;

    private CheckBox mCheckNoIntro;
    private CheckBox mCheckNoSound;
    private CheckBox mCheckNoShadows;
    private CheckBox mCheckDLights;
    private CheckBox mCheckNoSun;
    private CheckBox mCheckFastDxt;
    private Spinner mSpinnerGraphicsPreset;
    private java.util.List<GraphicsPresetItem> mGraphicsPresetList = new java.util.ArrayList<>();
    private ArrayAdapter<GraphicsPresetItem> mGraphicsPresetAdapter;
    private Spinner mSpinnerResolution;
    private java.util.List<ResolutionItem> mResolutionList = new java.util.ArrayList<>();
    private ArrayAdapter<ResolutionItem> mResolutionAdapter;
    private Spinner mSpinnerFpsLimit;
    private java.util.List<FpsLimitItem> mFpsLimitList = new java.util.ArrayList<>();
    private ArrayAdapter<FpsLimitItem> mFpsLimitAdapter;

    private Spinner mSpinnerRenderBackend;
    private TextView mTextRenderBackendStatus;
    private java.util.List<RenderBackendItem> mRenderBackendList = new java.util.ArrayList<>();
    private ArrayAdapter<RenderBackendItem> mRenderBackendAdapter;

    // Выбор движка: "auto" (сначала Monolith, потом openxray), "monolith",
    // "oxr". Передаётся нативному лаунчеру ключом "-engine <имя>".
    private Spinner mSpinnerEngine;
    private TextView mTextEngineStatus;
    private java.util.List<EngineItem> mEngineList = new java.util.ArrayList<>();
    private ArrayAdapter<EngineItem> mEngineAdapter;
    private EditText mEditCustomArgs;

    private TextView mLabelLookSens;
    private SeekBar mSeekLookSens;

    private TextView mLabelTouchOpacity;
    private SeekBar mSeekTouchOpacity;

    private TextView mLabelTouchScale;
    private SeekBar mSeekTouchScale;

    private Button mBtnEditTouchLayout;

    // Advanced graphics. The 41-row panel lives in GraphicsSettingsActivity; the
    // launcher only keeps the summary line and the overrides map, because that is
    // what user.ltx generation needs.
    private TextView mTextGraphicsSummary;

    private RadioButton mRadioDiffNovice;
    private RadioButton mRadioDiffStalker;
    private RadioButton mRadioDiffVeteran;
    private RadioButton mRadioDiffMaster;

    private Button mBtnStartNewGame;
    private Button mBtnStartGame;

    private SharedPreferences mPrefs;
    private GameProfileBinder mGameProfileBinder;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_launcher);

        mPrefs = getSharedPreferences(PREFS_NAME, MODE_PRIVATE);
        String savedPath = mPrefs.getString("game_path", null);
        AppLog.init(this, savedPath);
        AppLog.i("Launcher", "LauncherActivity onCreate started");

        if (savedInstanceState != null) {
            mPendingStartIsNewGame = savedInstanceState.getBoolean(STATE_PREP_IS_NEW_GAME, false);
            mPendingStartAwaited = savedInstanceState.getBoolean(STATE_PREP_AWAITED, false);
        }

        initViews();
        loadPreferences();
        checkAndRequestPermissions();
        checkGamePathStatus();
        AppLog.i("Launcher", "LauncherActivity onCreate finished");
    }

    @Override
    protected void onSaveInstanceState(Bundle outState) {
        super.onSaveInstanceState(outState);
        outState.putBoolean(STATE_PREP_IS_NEW_GAME, mPendingStartIsNewGame);
        outState.putBoolean(STATE_PREP_AWAITED, mPendingGameIntent != null || mPendingStartAwaited);
    }

    private void initViews() {
        mGameProfileBinder = new GameProfileBinder(this);
        mGameProfileBinder.bind();
        mEditGamePath = findViewById(R.id.edit_game_path);
        mBtnBrowsePath = findViewById(R.id.btn_browse_path);
        mBtnCheckPath = findViewById(R.id.btn_check_path);
        mBtnViewLogs = findViewById(R.id.btn_view_logs);
        mTextPathStatus = findViewById(R.id.text_path_status);
        mBtnImportZip = findViewById(R.id.btn_import_zip);

        mBtnBrowsePath.setOnClickListener(v -> openFolderPicker());
        mBtnCheckPath.setOnClickListener(v -> checkGamePathStatus());
        if (mBtnViewLogs != null) {
            mBtnViewLogs.setOnClickListener(v -> showLogsDialog());
        }
        if (mBtnImportZip != null) {
            mBtnImportZip.setOnClickListener(v -> openZipPicker());
        }

        mCheckNoIntro = findViewById(R.id.check_nointro);
        mCheckNoSound = findViewById(R.id.check_nosound);
        mCheckNoShadows = findViewById(R.id.check_noshadows);
        mCheckDLights = findViewById(R.id.check_dlights);
        mCheckNoSun = findViewById(R.id.check_nosun);
        mCheckFastDxt = findViewById(R.id.check_fastdxt);
        mSpinnerGraphicsPreset = findViewById(R.id.spinner_graphics_preset);
        setupGraphicsPresetSpinner();
        mSpinnerResolution = findViewById(R.id.spinner_resolution);
        setupResolutionSpinner();
        mSpinnerFpsLimit = findViewById(R.id.spinner_fps_limit);
        setupFpsLimitSpinner();
        mSpinnerRenderBackend = findViewById(R.id.spinner_render_backend);
        mTextRenderBackendStatus = findViewById(R.id.text_render_backend_status);
        setupRenderBackendSpinner();
        mSpinnerEngine = findViewById(R.id.spinner_engine);
        mTextEngineStatus = findViewById(R.id.text_engine_status);
        setupEngineSpinner();
        mEditCustomArgs = findViewById(R.id.edit_custom_args);

        mLabelLookSens = findViewById(R.id.label_look_sens);
        mSeekLookSens = findViewById(R.id.seek_look_sens);

        mLabelTouchOpacity = findViewById(R.id.label_touch_opacity);
        mSeekTouchOpacity = findViewById(R.id.seek_touch_opacity);

        mLabelTouchScale = findViewById(R.id.label_touch_scale);
        mSeekTouchScale = findViewById(R.id.seek_touch_scale);

        mBtnEditTouchLayout = findViewById(R.id.btn_edit_touch_layout);
        mTextGraphicsSummary = findViewById(R.id.text_graphics_summary);
        // The 41-row panel moved to GraphicsSettingsActivity; the launcher keeps
        // only the door and the summary line. The preset spinner stays here
        // because it is a launch-affecting choice like resolution and backend, but
        // both screens read and write the same prefs key so they agree.
        View btnOpenGraphics = findViewById(R.id.btn_open_graphics_settings);
        if (btnOpenGraphics != null) {
            btnOpenGraphics.setOnClickListener(v -> startActivity(
                    new Intent(this, GraphicsSettingsActivity.class)));
        }

        if (mBtnEditTouchLayout != null) {
            mBtnEditTouchLayout.setOnClickListener(v -> {
                Intent intent = new Intent(this, ControlLayoutEditorActivity.class);
                startActivity(intent);
            });
        }

        View btnDonation = findViewById(R.id.btn_donation_shop);
        if (btnDonation != null) {
            btnDonation.setOnClickListener(v -> showDonationShop());
        }

        View btnMods = findViewById(R.id.btn_manage_mods);
        if (btnMods != null) {
            btnMods.setOnClickListener(v -> {
                Intent intent = new Intent(this, ModManagerActivity.class);
                startActivity(intent);
            });
        }

        mBtnStartGame = findViewById(R.id.btn_start_game);

        mBtnCheckPath.setOnClickListener(v -> checkGamePathStatus());

        mEditGamePath.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int start, int count, int after) {}
            @Override public void onTextChanged(CharSequence s, int start, int count, int after) {}
            @Override
            public void afterTextChanged(Editable s) {
                checkGamePathStatus();
            }
        });

        // Seekbar listeners
        mSeekLookSens.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar seekBar, int progress, boolean fromUser) {
                float val = Math.max(5, progress) / 10.0f;
                mLabelLookSens.setText(String.format(Locale.US, "Camera sensitivity: %.1fx", val));
            }
            @Override public void onStartTrackingTouch(SeekBar seekBar) {}
            @Override public void onStopTrackingTouch(SeekBar seekBar) {}
        });

        mSeekTouchOpacity.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar seekBar, int progress, boolean fromUser) {
                int val = Math.max(20, progress);
                mLabelTouchOpacity.setText(String.format(Locale.US, "Button opacity: %d%%", val));
            }
            @Override public void onStartTrackingTouch(SeekBar seekBar) {}
            @Override public void onStopTrackingTouch(SeekBar seekBar) {}
        });

        mSeekTouchScale.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar seekBar, int progress, boolean fromUser) {
                int val = Math.max(70, progress);
                mLabelTouchScale.setText(String.format(Locale.US, "Button size: %d%%", val));
            }
            @Override public void onStartTrackingTouch(SeekBar seekBar) {}
            @Override public void onStopTrackingTouch(SeekBar seekBar) {}
        });

        mRadioDiffNovice = findViewById(R.id.radio_diff_novice);
        mRadioDiffStalker = findViewById(R.id.radio_diff_stalker);
        mRadioDiffVeteran = findViewById(R.id.radio_diff_veteran);
        mRadioDiffMaster = findViewById(R.id.radio_diff_master);

        mBtnStartNewGame = findViewById(R.id.btn_start_new_game);
        mBtnStartGame = findViewById(R.id.btn_start_game);

        mBtnStartNewGame.setOnClickListener(v -> launchGame(true));
        mBtnStartGame.setOnClickListener(v -> launchGame(false));
    }

    private void loadPreferences() {
        // Single-game build: STALKER Anomaly lives directly in /storage/emulated/0/Anomaly.
        // A path saved by an earlier install is always preferred over this default,
        // even if it points at the legacy /OpenXRay location, so an existing setup
        // keeps working without the user retyping it.
        String defaultPath = new File(Environment.getExternalStorageDirectory(), "Anomaly").getAbsolutePath();
        mEditGamePath.setText(mPrefs.getString("game_path", defaultPath));

        mCheckNoIntro.setChecked(mPrefs.getBoolean("nointro", true));
        // Sound is ON by default -- the user asked for it. The audio path is
        // still the one every field crash came from, so the engine side is what
        // got hardened rather than the default being flipped:
        //   - device enumeration no longer creates a throwaway OpenAL context
        //     (src/xrSound/OpenALDeviceList.cpp). That probe ran on a Task Worker
        //     thread and was the single most common way to die: OpenAL Soft picked
        //     ambisonic output, Android's HAL got a layout it could not map to
        //     legacy stereo, and AudioTrack::createTrack_l() called
        //     __android_log_assert() -- an abort with no error code to catch.
        //   - the real context is pinned to stereo @ 48 kHz
        //     (src/xrSound/SoundRender_CoreA.cpp).
        //   - CSoundPlayer::play() no longer dereferences an end() iterator when
        //     a sound is missing (src/xrGame/sound_player.cpp).
        // The box stays so it can still be turned off if a specific device's HAL
        // misbehaves. Its key is "nosound_v2" rather than "nosound" on purpose --
        // changing the default of an existing key does nothing for anyone who has
        // already launched the app once, because getBoolean() returns their stored
        // value. A fresh key is what actually moves existing installs.
        mCheckNoSound.setChecked(mPrefs.getBoolean("nosound_v2", false));
        mCheckNoShadows.setChecked(mPrefs.getBoolean("noshadows", false));
        mCheckDLights.setChecked(mPrefs.getBoolean("dlights", true));
        if (mCheckNoSun != null) {
            mCheckNoSun.setChecked(mPrefs.getBoolean("nosun", false));
        }
        if (mCheckFastDxt != null) {
            mCheckFastDxt.setChecked(mPrefs.getBoolean("fastdxt", true));
        }

        // Default to the weak-GPU preset. This port targets entry-level phones
        // (Helio G99/Mali-G57, Snapdragon 685/Adreno 610) where "none" left the
        // stock desktop defaults: 2048 shadow cascades, SSAO and sun details, on
        // a GPU that cannot hold 20 FPS with them. Anyone who wants the old
        // behaviour can still pick "None (set in game)" explicitly.
        //
        // The default follows the device's memory class on a fresh install,
        // because the level load -- not the frame rate -- is what fails on a
        // small-RAM phone. Field reports from 4 GB and 6 GB devices are the
        // process dying during client sync with the system reclaiming pages
        // underneath it, and the graph settings are the only lever the player
        // has before that point.
        //
        // Once the player picks a preset themselves this stops applying: their
        // choice is remembered from then on.
        String savedPreset = mPrefs.getString("graphics_preset", null);
        if (savedPreset == null) {
            // Potato (== the Minimum token plus the extra cuts: no SSAO, no sun
            // details, no actor shadows, 512 shadow map) for every RAM class.
            // Splitting it by device size would only matter if the bigger ones
            // could take something heavier, and 6 GB phones are exactly the ones
            // reported as dying during the level load -- there is no size in the
            // field that wants more.
            final long gb = totalRamGb();
            savedPreset = "potato";
            AppLog.i("Launcher", "First run on a " + gb + " GB device ("
                    + AppLog.deviceMemoryClass(this) + "): defaulting the graphics preset to "
                    + savedPreset + ".");
        }
        int presetIndex = 0;
        for (int i = 0; i < mGraphicsPresetList.size(); i++) {
            if (mGraphicsPresetList.get(i).id.equals(savedPreset)) {
                presetIndex = i;
                break;
            }
        }
        if (mSpinnerGraphicsPreset != null) {
            mSpinnerGraphicsPreset.setSelection(presetIndex);
        }

        if (!mPrefs.getBoolean("custom_args_v2_initialized", false)) {
            String customArgs = mPrefs.getString("custom_args", "");
            if (customArgs.isEmpty()) {
                customArgs = "-xclsx";
            } else if (!customArgs.contains("-xclsx")) {
                customArgs = (customArgs + " -xclsx").trim();
            }
            mEditCustomArgs.setText(customArgs);
            mPrefs.edit().putBoolean("custom_args_v2_initialized", true).apply();
        } else {
            mEditCustomArgs.setText(mPrefs.getString("custom_args", "-xclsx"));
        }

        int lookSens = mPrefs.getInt("look_sens", 10);
        mSeekLookSens.setProgress(lookSens);
        mLabelLookSens.setText(String.format(Locale.US, "Camera sensitivity: %.1fx", lookSens / 10.0f));

        int opacity = mPrefs.getInt("touch_opacity", 60);
        mSeekTouchOpacity.setProgress(opacity);
        mLabelTouchOpacity.setText(String.format(Locale.US, "Button opacity: %d%%", opacity));

        int scale = mPrefs.getInt("touch_scale", 100);
        mSeekTouchScale.setProgress(scale);
        mLabelTouchScale.setText(String.format(Locale.US, "Button size: %d%%", scale));

        int savedW = mPrefs.getInt("res_width", 0);
        int savedH = mPrefs.getInt("res_height", 0);
        int selectedIndex = 0;
        for (int i = 0; i < mResolutionList.size(); i++) {
            ResolutionItem item = mResolutionList.get(i);
            if (item.width == savedW && item.height == savedH) {
                selectedIndex = i;
                break;
            }
        }
        if (mSpinnerResolution != null) {
            mSpinnerResolution.setSelection(selectedIndex);
        }

        String savedBackend = mPrefs.getString("render_backend", "native");
        int backendIndex = 0;
        for (int i = 0; i < mRenderBackendList.size(); i++) {
            RenderBackendItem item = mRenderBackendList.get(i);
            if (item.id.equals(savedBackend)) {
                backendIndex = i;
                break;
            }
        }
        if (mSpinnerRenderBackend != null) {
            mSpinnerRenderBackend.setSelection(backendIndex);
            updateRenderBackendStatus();
        }

        // Выбор движка (авто / Monolith / openxray)
        String savedEngine = mPrefs.getString("engine_choice", "auto");
        int engineIndex = 0;
        for (int i = 0; i < mEngineList.size(); i++) {
            EngineItem item = mEngineList.get(i);
            if (item.id.equals(savedEngine)) {
                engineIndex = i;
                break;
            }
        }
        if (mSpinnerEngine != null) {
            mSpinnerEngine.setSelection(engineIndex);
            updateEngineStatus();
        }

        String diff = mPrefs.getString("difficulty", "gd_novice");
        if ("gd_stalker".equals(diff)) mRadioDiffStalker.setChecked(true);
        else if ("gd_veteran".equals(diff)) mRadioDiffVeteran.setChecked(true);
        else if ("gd_master".equals(diff)) mRadioDiffMaster.setChecked(true);
        else mRadioDiffNovice.setChecked(true);

        loadGraphicsOverrides();
        refreshGraphicsSummary();
    }

    // =====================================================================
    // Advanced graphics panel
    //
    // The preset spinner picks a whole look at once; these controls let the user
    // take one aspect of it and leave the rest alone. An override is written to
    // user.ltx *after* the _preset line, so it wins over the preset without
    // needing a new preset per combination -- which is what made fine tuning
    // impossible before: changing the draw distance also reset the shadows.
    //
    // Overrides live in mGfxOverrides and are mirrored into prefs as JSON, so a
    // relaunch does not lose them and "did the user change anything" can feed
    // the signature that decides whether user.ltx gets rewritten at all.
    // =====================================================================

    private static final String KEY_GFX_OVERRIDES = "gfx_overrides";

    /** cv -> value the user set by hand. Empty entries are not stored. */
    private final java.util.Map<String, String> mGfxOverrides = new java.util.LinkedHashMap<>();

    private String currentPresetId() {
        if (mSpinnerGraphicsPreset != null
                && mSpinnerGraphicsPreset.getSelectedItem() instanceof GraphicsPresetItem) {
            return ((GraphicsPresetItem) mSpinnerGraphicsPreset.getSelectedItem()).id;
        }
        return "balanced";
    }

    /**
     * Re-reads the overrides whenever the launcher comes back to the front.
     *
     * <p>GraphicsSettingsActivity edits the same prefs blob this class turns into
     * user.ltx, and the launcher may have been sitting underneath it the whole
     * time. Without this the summary line -- and the values actually written at
     * the next launch -- would still reflect whatever was in effect before the
     * user went in to change something, which reads as the settings being ignored.
     */
    @Override
    protected void onResume() {
        super.onResume();
        loadGraphicsOverrides();
        refreshGraphicsSummary();
    }

    private void loadGraphicsOverrides() {
        mGfxOverrides.clear();
        String json = mPrefs.getString(KEY_GFX_OVERRIDES, null);
        if (json == null || json.isEmpty()) return;
        try {
            org.json.JSONObject o = new org.json.JSONObject(json);
            java.util.Iterator<String> it = o.keys();
            while (it.hasNext()) {
                String key = it.next();
                // Guard against a stale prefs blob naming a cv the panel no
                // longer owns: writing an unknown key to user.ltx produces an
                // "Unknown command" line on every launch for ever.
                if (GraphicsOptions.find(key) != null) {
                    mGfxOverrides.put(key, o.getString(key));
                }
            }
        } catch (Exception e) {
            AppLog.e("Launcher", "Could not read saved graphics overrides: " + e.getMessage());
        }
    }

    /**
     * The preset spinner lives here rather than on the graphics screen because it
     * is a launch-affecting choice like resolution and backend. Editing the 41
     * individual settings is GraphicsSettingsActivity's job; both write the same
     * prefs keys, so they always agree.
     */
    private void onPresetChanged() {
        refreshGraphicsSummary();
    }


    private void refreshGraphicsSummary() {
        if (mTextGraphicsSummary == null) return;
        int n = mGfxOverrides.size();
        if (n == 0) {
            mTextGraphicsSummary.setText("Using the \"" + currentPresetId()
                    + "\" preset defaults. Change any setting to override it.");
        } else {
            mTextGraphicsSummary.setText(n + " setting" + (n == 1 ? "" : "s")
                    + " overridden on top of \"" + currentPresetId() + "\".");
        }
    }

    private void persistGraphicsOverrides() {
        try {
            org.json.JSONObject o = new org.json.JSONObject();
            for (java.util.Map.Entry<String, String> e : mGfxOverrides.entrySet()) {
                o.put(e.getKey(), e.getValue());
            }
            mPrefs.edit().putString(KEY_GFX_OVERRIDES, o.toString()).apply();
        } catch (Exception e) {
            AppLog.e("Launcher", "Could not save graphics overrides: " + e.getMessage());
        }
    }

    private int dp(int v) {
        return Math.round(v * getResources().getDisplayMetrics().density);
    }

    private void savePreferences() {
        // Panel listeners already persist as the user drags, but persisting here
        // as well covers the launch buttons, which call savePreferences() without
        // touching a control.
        persistGraphicsOverrides();

        String diff = "gd_novice";
        if (mRadioDiffStalker.isChecked()) diff = "gd_stalker";
        else if (mRadioDiffVeteran.isChecked()) diff = "gd_veteran";
        else if (mRadioDiffMaster.isChecked()) diff = "gd_master";

        mPrefs.edit()
            .putString("game_path", mEditGamePath.getText().toString().trim())
            .putString("difficulty", diff)
            .putBoolean("nointro", mCheckNoIntro.isChecked())
            .putBoolean("nosound_v2", mCheckNoSound.isChecked())
            .putBoolean("noshadows", mCheckNoShadows.isChecked())
            .putBoolean("dlights", mCheckDLights.isChecked())
            .putBoolean("nosun", mCheckNoSun != null && mCheckNoSun.isChecked())
            .putBoolean("fastdxt", mCheckFastDxt != null && mCheckFastDxt.isChecked())
            .putString("custom_args", mEditCustomArgs.getText().toString().trim())
            .putInt("look_sens", Math.max(5, mSeekLookSens.getProgress()))
            .putInt("touch_opacity", Math.max(20, mSeekTouchOpacity.getProgress()))
            .putInt("touch_scale", Math.max(70, mSeekTouchScale.getProgress()))
            .apply();

        if (mSpinnerResolution != null && mSpinnerResolution.getSelectedItem() instanceof ResolutionItem) {
            ResolutionItem item = (ResolutionItem) mSpinnerResolution.getSelectedItem();
            mPrefs.edit()
                .putInt("res_width", item.width)
                .putInt("res_height", item.height)
                .apply();
        }

        if (mSpinnerRenderBackend != null && mSpinnerRenderBackend.getSelectedItem() instanceof RenderBackendItem) {
            RenderBackendItem item = (RenderBackendItem) mSpinnerRenderBackend.getSelectedItem();
            mPrefs.edit()
                .putString("render_backend", item.id)
                .apply();
        }

        if (mSpinnerEngine != null && mSpinnerEngine.getSelectedItem() instanceof EngineItem) {
            EngineItem item = (EngineItem) mSpinnerEngine.getSelectedItem();
            mPrefs.edit()
                .putString("engine_choice", item.id)
                .apply();
        }

        if (mSpinnerGraphicsPreset != null && mSpinnerGraphicsPreset.getSelectedItem() instanceof GraphicsPresetItem) {
            GraphicsPresetItem item = (GraphicsPresetItem) mSpinnerGraphicsPreset.getSelectedItem();
            mPrefs.edit()
                .putString("graphics_preset", item.id)
                .apply();
        }
    }

    private void checkGamePathStatus() {
        String pathStr = mEditGamePath.getText().toString().trim();
        if (pathStr.isEmpty()) {
            mTextPathStatus.setText("Path not specified");
            mTextPathStatus.setTextColor(ContextCompat.getColor(this, R.color.status_red));
            return;
        }

        // Single game: the archives live directly in the game folder. Anomaly is
        // CoP-engine based, so the .db archives sit in subfolders
        // (levels/, resources/, localization/, ...).
        File dir = new File(pathStr);

        File[] dbFiles = AppLog.collectDatabaseArchives(dir);
        if (dbFiles != null && dbFiles.length > 0) {
            String mods = describeMods(dir);
            mTextPathStatus.setText("✓ Found " + dbFiles.length + " game archives in "
                    + dir.getAbsolutePath() + mods + TextureCache.describe(dir));
            mTextPathStatus.setTextColor(ContextCompat.getColor(this, R.color.status_green));
        } else {
            mTextPathStatus.setText("✗ No Anomaly game archives in " + dir.getAbsolutePath() + " — copy the game there");
            mTextPathStatus.setTextColor(ContextCompat.getColor(this, R.color.status_red));
        }
    }

    // Mods are mounted from <game>/mods/ (see $arch_dir_mods$ in fsgame.ltx):
    // every *.db archive dropped in there is loaded on top of the base game,
    // and a folder with a gamedata/ tree inside works the same way. Report what
    // is actually there so a mod that silently failed to mount is obvious.
    private String describeMods(File gameDir) {
        File mods = new File(gameDir, "mods");
        if (!mods.isDirectory()) {
            return "";
        }
        int db = 0;
        int folders = 0;
        File[] entries = mods.listFiles();
        if (entries != null) {
            for (File f : entries) {
                if (f.isFile() && f.getName().toLowerCase().endsWith(".db")) {
                    db++;
                } else if (f.isDirectory() && new File(f, "gamedata").isDirectory()) {
                    folders++;
                }
            }
        }
        if (db == 0 && folders == 0) {
            return "";
        }
        return " · mods: " + db + " archive(s), " + folders + " folder(s)";
    }

    // Возвращает каталог, который реально содержит fsgame.ltx.
    // Движок получает его в -game_path и делает туда chdir (LocatorAPI.cpp),
    // поэтому путь обязан указывать на папку с fsgame.ltx, а не на её родителя.
    //
    // Поддерживаемые раскладки:
    //   /sdcard/OpenXRay/anom   — Anomaly: fsgame.ltx лежит прямо здесь
    //   /sdcard/OpenXRay/cop    — CoP: fsgame.ltx прямо здесь
    //   /sdcard/OpenXRay        — корень установки, игры в подпапках
    //   /sdcard/OpenXRay/soc    — legacy-путь, сохранённый прошлой версией
    private String resolveGameRoot(String basePath) {
        if (basePath == null) return "";
        String trimmed = basePath.trim();
        while (trimmed.length() > 1 && trimmed.endsWith(File.separator)) {
            trimmed = trimmed.substring(0, trimmed.length() - 1);
        }
        if (trimmed.isEmpty()) return trimmed;

        final File base = new File(trimmed);
        if (hasFsgame(base)) {
            AppLog.i("Launcher", "Game root: " + base.getAbsolutePath() + " (fsgame.ltx found)");
            return base.getAbsolutePath();
        }

        // Путь может быть корнем установки, где каждая игра лежит в отдельной
        // подпапке, а fsgame.ltx — внутри неё.
        final String[] known = { "anom", "anomaly", "cop", "cs", "soc", "shoc" };
        for (String name : known) {
            File candidate = new File(base, name);
            if (hasFsgame(candidate)) {
                AppLog.i("Launcher", "Game root: " + candidate.getAbsolutePath()
                        + " (found under configured path)");
                return candidate.getAbsolutePath();
            }
        }
        File[] subs = base.listFiles();
        if (subs != null) {
            java.util.Arrays.sort(subs, (a, b) -> a.getName().compareToIgnoreCase(b.getName()));
            for (File sub : subs) {
                if (sub.isDirectory() && hasFsgame(sub)) {
                    AppLog.i("Launcher", "Game root: " + sub.getAbsolutePath()
                            + " (auto-detected subfolder)");
                    return sub.getAbsolutePath();
                }
            }
        }

        // Старая раскладка: сохранён путь .../cop, а fsgame.ltx — уровнем выше.
        File parent = base.getParentFile();
        if (hasFsgame(parent)) {
            AppLog.i("Launcher", "Game root: " + parent.getAbsolutePath()
                    + " (legacy mode folder stripped)");
            return parent.getAbsolutePath();
        }

        // Ничего не нашли — оставляем введённый путь, чтобы ошибка была видна
        // в логе аудита, а не подменялась молча чужим каталогом.
        AppLog.w("Launcher", "fsgame.ltx not found near " + base.getAbsolutePath()
                + "; using the configured path as-is");
        return base.getAbsolutePath();
    }

    private static boolean hasFsgame(File dir) {
        return dir != null && dir.isDirectory() && new File(dir, "fsgame.ltx").isFile();
    }

    // Called right before the game starts: make sure the mod mount points exist
    // so the user can copy something in, and never fail if storage is read-only.
    private void prepareModFolders(File gameDir) {
        for (String name : new String[] { "mods", "patches", "gamedata" }) {
            try {
                File d = new File(gameDir, name);
                if (!d.exists()) {
                    d.mkdirs();
                }
            } catch (Exception ignored) {}
        }
    }

    // Texture preparation marker, written by src/utils/texprep/texprep.cpp.
    // Describe/check/invalidate live in TextureCache, which the game activity
    // uses as well.

    private void checkAndRequestPermissions() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            if (!Environment.isExternalStorageManager()) {
                try {
                    Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
                    intent.setData(Uri.parse("package:" + getPackageName()));
                    startActivity(intent);
                } catch (Exception e) {
                    Intent intent = new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION);
                    startActivity(intent);
                }
            }
        } else {
            if (ContextCompat.checkSelfPermission(this, Manifest.permission.WRITE_EXTERNAL_STORAGE)
                    != PackageManager.PERMISSION_GRANTED) {
                ActivityCompat.requestPermissions(this, new String[] {
                    Manifest.permission.READ_EXTERNAL_STORAGE,
                    Manifest.permission.WRITE_EXTERNAL_STORAGE
                }, PERMISSION_REQUEST_CODE);
            }
        }
    }

    private void launchGame(boolean isNewGame) {
        savePreferences();

        String basePath = mEditGamePath.getText().toString().trim();
        String pathStr = resolveGameRoot(basePath);

        File dir = new File(pathStr);
        if (!pathStr.isEmpty() && !dir.exists()) {
            try {
                dir.mkdirs();
            } catch (Exception ignored) {}
        }

        // Build args string
        StringBuilder argsBuilder = new StringBuilder();

        // Ключ выбора движка: "-engine monolith" / "-engine oxr".
        // "auto" — не передаём ничего, нативный лаунчер сам берёт Monolith,
        // а если его нет — openxray.
        String engineChoice = "auto";
        if (mSpinnerEngine != null && mSpinnerEngine.getSelectedItem() instanceof EngineItem) {
            engineChoice = ((EngineItem) mSpinnerEngine.getSelectedItem()).id;
        }
        if (!"auto".equals(engineChoice)) {
            argsBuilder.append("-engine ").append(engineChoice).append(" ");
        }

        // Anomaly is a single, CoP-engine based install: no -soc/-cs/-cop flag.
        // OpenGL (-rgl) is always enabled.
        argsBuilder.append("-rgl ");
        // Ключ режима движка (-cop / -cs / -soc) из выбранного профиля.
        String profileArgs = profileEngineArgs();
        if (!profileArgs.isEmpty()) {
            argsBuilder.append(profileArgs);
        }
        if (mCheckNoIntro.isChecked()) {
            argsBuilder.append("-nointro ");
        }
        if (mCheckNoSound.isChecked()) {
            argsBuilder.append("-nosound ");
        }
        if (mCheckNoShadows.isChecked()) {
            argsBuilder.append("-noshadows ");
        }
        if (!mCheckDLights.isChecked()) {
            argsBuilder.append("-nodlights -sunstatic ");
        }

        String customArgs = mEditCustomArgs.getText().toString().trim();
        if (!customArgs.isEmpty()) {
            argsBuilder.append(customArgs).append(" ");
        }

        if (!pathStr.isEmpty()) {
            argsBuilder.append("-game_path \"").append(pathStr).append("\" ");
        }

        // ----- Авто-оптимизация под устройства с 4 ГБ ОЗУ и меньше -----
        final long totalRamGb = totalRamGb();
        if (totalRamGb > 0 && totalRamGb <= 4) {
            // Включаем стриминг текстур и уровней, ограничиваем бюджет GPU
            argsBuilder.append("-rs_texture_streaming 1 ");
            argsBuilder.append("-rs_texture_budget_mb 192 ");
            argsBuilder.append("-rs_level_streaming 1 ");
            argsBuilder.append("-rs_streaming_radius 50 ");
            AppLog.i("Launcher", "Low-memory device (<=4 GB RAM): enabled texture+level streaming, "
                    + "texture budget 192 MB");
        } else if (totalRamGb > 0 && totalRamGb <= 6) {
            argsBuilder.append("-rs_texture_streaming 1 ");
            argsBuilder.append("-rs_texture_budget_mb 256 ");
            AppLog.i("Launcher", "Mid-memory device (<=6 GB RAM): enabled texture streaming, "
                    + "texture budget 256 MB");
        }

        String diff = null;
        if (isNewGame) {
            diff = "gd_novice";
            if (mRadioDiffStalker.isChecked()) diff = "gd_stalker";
            else if (mRadioDiffVeteran.isChecked()) diff = "gd_veteran";
            else if (mRadioDiffMaster.isChecked()) diff = "gd_master";

            argsBuilder.append("-difficulty ").append(diff).append(" ");
            argsBuilder.append("-start server(all/single/alife/new) client(localhost) ");
        }

        ResolutionItem selectedRes = (mSpinnerResolution != null && mSpinnerResolution.getSelectedItem() instanceof ResolutionItem)
            ? (ResolutionItem) mSpinnerResolution.getSelectedItem()
            : null;
        int resW = (selectedRes != null) ? selectedRes.width : 0;
        int resH = (selectedRes != null) ? selectedRes.height : 0;

        boolean noSun = mCheckNoSun != null && mCheckNoSun.isChecked();
        String graphicsPreset = "balanced";
        if (mSpinnerGraphicsPreset != null && mSpinnerGraphicsPreset.getSelectedItem() instanceof GraphicsPresetItem) {
            graphicsPreset = ((GraphicsPresetItem) mSpinnerGraphicsPreset.getSelectedItem()).id;
        }

        updateUserLtxSettingsIfChanged(pathStr, diff, mCheckNoShadows.isChecked(), mCheckDLights.isChecked(), noSun, mCheckFastDxt != null && mCheckFastDxt.isChecked(), graphicsPreset, resW, resH);
        applyRenderScale(pathStr, resW, resH);

        prepareModFolders(dir);
        AppLog.i("Launcher", "Mods mount: " + dir.getAbsolutePath() + "/mods" + describeMods(dir));

        float sens = Math.max(5, mSeekLookSens.getProgress()) / 10.0f;
        float opacity = Math.max(20, mSeekTouchOpacity.getProgress()) / 100.0f;
        float scale = Math.max(70, mSeekTouchScale.getProgress()) / 100.0f;

        String renderBackend = "native";
        if (mSpinnerRenderBackend != null && mSpinnerRenderBackend.getSelectedItem() instanceof RenderBackendItem) {
            renderBackend = ((RenderBackendItem) mSpinnerRenderBackend.getSelectedItem()).id;
        }

        String finalArgs = argsBuilder.toString().trim();
        AppLog.i("Launcher", "Starting MonolithActivity: isNewGame=" + isNewGame + ", renderBackend=" + renderBackend + ", args: " + finalArgs);

        Intent gameIntent = new Intent(this, MonolithActivity.class);
        gameIntent.putExtra("extra_args", finalArgs);
        gameIntent.putExtra("extra_game_path", pathStr);
        gameIntent.putExtra("extra_render_backend", renderBackend);
        gameIntent.putExtra("extra_look_sensitivity", sens);
        gameIntent.putExtra("extra_touch_opacity", opacity);
        gameIntent.putExtra("extra_touch_scale", scale);

        // First start of a game (or the first start after new files appeared):
        // convert the textures to the compressed format this device uses. The
        // conversion runs in its own process and the game is started from
        // onActivityResult once it is done. It is skippable and resumable --
        // when it does not finish, the renderer falls back to decoding the
        // original .dds data on the CPU.
        if (TextureCache.needsPreparation(dir)) {
            mPendingGameIntent = gameIntent;
            mPendingStartIsNewGame = isNewGame;
            mPendingStartAwaited = true;
            Intent prepIntent = new Intent(this, TexPrepActivity.class);
            prepIntent.putExtra(TexPrepActivity.EXTRA_GAME_PATH, pathStr);
            AppLog.i("Launcher", "Starting texture preparation for " + dir.getAbsolutePath());
            Toast.makeText(this, "Preparing textures (first start of this game)", Toast.LENGTH_LONG).show();
            startActivityForResult(prepIntent, TEXTURE_PREP_REQUEST_CODE);
            return;
        }

        startActivity(gameIntent);
    }

    private void showLogsDialog() {
        // Single game: the configured path IS the game folder (no per-mode
        // subfolder).
        String basePath = mEditGamePath.getText().toString().trim();
        File logDir = (basePath != null && !basePath.isEmpty())
            ? new File(basePath)
            : new File(Environment.getExternalStorageDirectory(), "Anomaly");

        File appLogFile = new File(logDir, "monolith_app.log");
        File logcatFile = new File(logDir, "monolith_logcat.log");
        File appLogBkpFile = new File(logDir, "monolith_app.log.bkp");
        File logcatBkpFile = new File(logDir, "monolith_logcat.log.bkp");
        File engineLog = AppLog.findEngineLog(logDir);

        StringBuilder content = new StringBuilder();
        content.append("Log directory: ").append(logDir.getAbsolutePath()).append("\n\n");

        if (appLogFile.exists()) {
            content.append("=== [monolith_app.log (Current Session)] ===\n");
            content.append(readLastLines(appLogFile, 150)).append("\n\n");
        } else {
            content.append("monolith_app.log: not found\n\n");
        }

        if (appLogBkpFile.exists() && appLogBkpFile.length() > 0) {
            content.append("=== [monolith_app.log.bkp (Previous Session / Crash)] ===\n");
            content.append(readLastLines(appLogBkpFile, 150)).append("\n\n");
        }

        // The engine writes its own log; fatal engine errors (CHECK_OR_EXIT,
        // R_ASSERT) only ever appear there.
        if (engineLog != null) {
            content.append("=== [").append(engineLog.getName()).append(" (Engine Log)] (last 200 lines) ===\n");
            content.append(readLastLines(engineLog, 200)).append("\n\n");
            File engineLogBkp = new File(engineLog.getParentFile(),
                    engineLog.getName().replaceAll("\\.log$", ".bkp"));
            if (engineLogBkp.exists() && engineLogBkp.length() > 0) {
                content.append("=== [").append(engineLogBkp.getName()).append(" (Engine Log, Previous Session)] (last 200 lines) ===\n");
                content.append(readLastLines(engineLogBkp, 200)).append("\n\n");
            }
        } else {
            content.append("=== [Engine Log] ===\n");
            content.append("No engine *.log found: the engine never got far enough to create its log.\n\n");
        }

        // Per-stage resident memory. Small, always written, and the only place
        // the numbers live when the engine dies mid-load and never flushes its
        // own log -- which is exactly the case that kills 6 GB phones.
        File memLog = new File(new File(Environment.getExternalStorageDirectory(), "Anomaly"), "memory.log");
        if (memLog.exists() && memLog.length() > 0) {
            content.append("=== [memory.log (RSS per load stage)] ===\n");
            content.append(readLastLines(memLog, 60)).append("\n\n");
        }

        // Native crash report. handler_base() in xrDebug.cpp writes this before
        // it exits, so it is the only evidence that exists when the engine dies
        // before it opens its own log -- which is exactly the case the section
        // above reports as "never got far enough". Without it every such report
        // came back with no cause at all.
        File crashLog = new File(new File(Environment.getExternalStorageDirectory(), "Anomaly"), "crash.log");
        if (crashLog.exists() && crashLog.length() > 0) {
            content.append("=== [crash.log (Native Crash Backtrace)] ===\n");
            content.append(readLastLines(crashLog, 80)).append("\n\n");
        }

        // The frame trace is the other file the engine writes outside its log,
        // and on a stalled start it holds the phase timings even when the log
        // was never opened.
        File frameTrace = new File(logDir, "frame_trace.log");
        if (frameTrace.exists() && frameTrace.length() > 0) {
            content.append("=== [frame_trace.log (last 60 lines)] ===\n");
            content.append(readLastLines(frameTrace, 60)).append("\n\n");
        }

        // fsgame.ltx decides which .db archives get mounted - dump it verbatim.
        File fsgame = new File(logDir, "fsgame.ltx");
        if (fsgame.exists()) {
            content.append("=== [fsgame.ltx] ===\n");
            String fsgameText = AppLog.readTextFile(fsgame);
            content.append(fsgameText != null ? fsgameText : "(unreadable)").append("\n\n");
        }

        if (logcatFile.exists()) {
            content.append("=== [monolith_logcat.log] (last 100 lines) ===\n");
            content.append(readLastLines(logcatFile, 100)).append("\n");
        }

        if (logcatBkpFile.exists() && logcatBkpFile.length() > 0) {
            content.append("\n=== [monolith_logcat.log.bkp (Previous Session Logcat)] (last 100 lines) ===\n");
            content.append(readLastLines(logcatBkpFile, 100)).append("\n");
        }

        // Native crashes are logged by the system ("Fatal signal 11"), not by the
        // app, so a plain logcat capture of our own pid never sees them.
        String crashBuffer = readLogcatBuffer("crash");
        if (crashBuffer != null && !crashBuffer.isEmpty()) {
            content.append("\n=== [logcat -b crash (Native Crash / Tombstone)] (last 80 lines) ===\n");
            content.append(crashBuffer).append("\n");
        }

        android.widget.ScrollView sv = new android.widget.ScrollView(this);
        TextView tv = new TextView(this);
        tv.setText(content.toString());
        tv.setTextSize(11);
        tv.setPadding(30, 20, 30, 20);
        tv.setTextIsSelectable(true);
        tv.setTypeface(android.graphics.Typeface.MONOSPACE);
        sv.addView(tv);

        new AlertDialog.Builder(this)
            .setTitle("Monolith Logs")
            .setView(sv)
            .setPositiveButton("Share Zip", (dialog, which) -> {
                File report = new File(logDir, "monolith_report.txt");
                try (BufferedWriter writer = new BufferedWriter(new FileWriter(report, false))) {
                    writer.write(content.toString());
                } catch (Exception e) {
                    Toast.makeText(this, "Could not save report: " + e.getMessage(), Toast.LENGTH_LONG).show();
                    return;
                }
                shareLogsZip(logDir, report);
            })
            .setNeutralButton("Copy to Clipboard", (dialog, which) -> {
                ClipboardManager clipboard = (ClipboardManager) getSystemService(CLIPBOARD_SERVICE);
                ClipData clip = ClipData.newPlainText("Monolith Logs", content.toString());
                if (clipboard != null) {
                    clipboard.setPrimaryClip(clip);
                    Toast.makeText(this, "Logs copied to clipboard", Toast.LENGTH_SHORT).show();
                }
            })
            .setNegativeButton("Close", null)
            .show();
    }

    private void shareLogsZip(File logDir, File report) {
        File zipFile = new File(logDir, "monolith_logs.zip");
        try (java.util.zip.ZipOutputStream zos = new java.util.zip.ZipOutputStream(
                new java.io.FileOutputStream(zipFile))) {
            addToZip(zos, report, report.getName());
            for (String name : new String[]{
                    "monolith_app.log", "monolith_app.log.bkp",
                    "monolith_logcat.log", "monolith_logcat.log.bkp",
                    "frame_trace.log", "fsgame.ltx"}) {
                File f = new File(logDir, name);
                if (f.exists() && f.length() > 0) addToZip(zos, f, name);
            }
            File engineLog = AppLog.findEngineLog(logDir);
            if (engineLog != null) {
                addToZip(zos, engineLog, engineLog.getName());
                File bkp = new File(engineLog.getParentFile(),
                        engineLog.getName().replaceAll("\\.log$", ".bkp"));
                if (bkp.exists() && bkp.length() > 0) addToZip(zos, bkp, bkp.getName());
            }
            File userLtx = new File(logDir, "_appdata_/user.ltx");
            if (userLtx.exists()) addToZip(zos, userLtx, "user.ltx");
        } catch (Exception e) {
            Toast.makeText(this, "Could not create zip: " + e.getMessage(), Toast.LENGTH_LONG).show();
            return;
        }

        android.net.Uri uri = androidx.core.content.FileProvider.getUriForFile(
                this, getPackageName() + ".fileprovider", zipFile);
        android.content.Intent share = new android.content.Intent(android.content.Intent.ACTION_SEND);
        share.setType("application/zip");
        share.putExtra(android.content.Intent.EXTRA_STREAM, uri);
        share.addFlags(android.content.Intent.FLAG_GRANT_READ_URI_PERMISSION);
        share.setClipData(android.content.ClipData.newUri(getContentResolver(), "logs", uri));
        startActivity(android.content.Intent.createChooser(share, "Share logs"));
    }

    private static void addToZip(java.util.zip.ZipOutputStream zos, File f, String entryName)
            throws java.io.IOException {
        zos.putNextEntry(new java.util.zip.ZipEntry(entryName));
        try (java.io.FileInputStream fis = new java.io.FileInputStream(f)) {
            byte[] buf = new byte[64 * 1024];
            int n;
            while ((n = fis.read(buf)) > 0) zos.write(buf, 0, n);
        }
        zos.closeEntry();
    }

    // Reads a logcat buffer without -f. Returns null when the app is not
    // allowed to read it (crash buffer needs READ_LOGS on modern Android).
    private String readLogcatBuffer(String buffer) {
        try {
            ProcessBuilder pb = new ProcessBuilder("logcat", "-b", buffer, "-d", "-v", "threadtime", "-t", "80");
            Process p = pb.start();
            StringBuilder sb = new StringBuilder();
            try (BufferedReader reader = new BufferedReader(
                    new java.io.InputStreamReader(p.getInputStream(), java.nio.charset.StandardCharsets.UTF_8))) {
                String line;
                while ((line = reader.readLine()) != null) {
                    sb.append(line).append('\n');
                }
            }
            p.waitFor();
            return sb.toString().trim();
        } catch (Exception e) {
            return null;
        }
    }

    private String readLastLines(File file, int maxLines) {
        if (!file.exists()) return "";
        java.util.LinkedList<String> lines = new java.util.LinkedList<>();
        try (BufferedReader reader = new BufferedReader(new FileReader(file))) {
            String line;
            while ((line = reader.readLine()) != null) {
                lines.add(line);
                if (lines.size() > maxLines) {
                    lines.removeFirst();
                }
            }
        } catch (Exception e) {
            return "Error reading log: " + e.getMessage();
        }
        StringBuilder sb = new StringBuilder();
        for (String l : lines) {
            sb.append(l).append("\n");
        }
        return sb.toString();
    }

    // Engine _preset tokens (see qpreset_token in xrRender_console.cpp).
    // "none" means the launcher does not manage graphics at all (set in game).
    private static String presetTokenForId(String presetId) {
        if ("none".equals(presetId)) return null;
        if ("minimum".equals(presetId)) return "Minimum";
        if ("low".equals(presetId)) return "Low";
        if ("high".equals(presetId)) return "High";
        if ("extreme".equals(presetId)) return "Extreme";
        if ("potato".equals(presetId)) return "Minimum";
        return "Default";
    }

    // Extra cheap settings applied on top of Minimum for the Potato preset.
    // All names verified against xrRender_console.cpp console commands.
    private static final String[][] POTATO_EXTRA_SETTINGS = {
        {"r2_ssao_mode", "disabled"},
        {"r2_ssao", "off"},
        {"r2_sun_shafts", "st_opt_off"},
        {"r2_sun_quality", "st_opt_low"},
        {"r2_sun_details", "off"},
        {"r__actor_shadow", "off"},
        {"r2_smap_size", "512"},
        {"r2_dof_enable", "off"},
        {"r3_msaa", "st_opt_off"},
        {"r2_volumetric_lights", "off"},
        {"r3_volumetric_smoke", "off"},
        {"r3_dynamic_wet_surfaces", "off"},
        {"r3_water_refl", "st_opt_off"},
        {"r2_steep_parallax", "off"},
        {"r2_detail_bump", "off"},
        {"r2_soft_water", "off"},
        {"r2_soft_particles", "off"},
        {"r__tf_aniso", "1"},
        {"r__detail_density", "0.3"},
        {"r2_aa", "off"},
    };

    // Graphics keys fully managed by the launcher: old values are dropped from
    // user.ltx and re-appended after the _preset line, so switching presets
    // never leaves stale overrides behind.
    private static final String[] MANAGED_GRAPHICS_KEYS = {
        "_preset",
        "r2_sun", "r2_sun_details", "r__actor_shadow",
        "r2_volumetric_lights", "r2_slight_fade", "r2_static_lighting",
        "r2_ssao_mode", "r2_ssao", "r2_sun_shafts", "r2_sun_quality",
        "r2_smap_size", "r2_dof_enable", "r3_msaa",
        "r3_volumetric_smoke", "r3_dynamic_wet_surfaces", "r3_water_refl",
        "r2_steep_parallax", "r2_detail_bump", "r2_soft_water",
        "r2_soft_particles", "r__tf_aniso", "r__detail_density", "r2_aa",
        // Extra aspects covered per preset below.
        "r2_tf_mipbias", "r__geometry_lod", "r2_ssa_lod_a", "r2_ssa_lod_b",
        "r2_sun_far", "rs_skeleton_update", "r__fast_dxt",
        // Android internal render resolution. Kept managed here so an old
        // vid_mode left over from previous builds cannot outlive this update.
        "render_scale", "vid_mode", "rs_fps_limit", "rs_fps_limit_in_menu",
    };

    /**
     * Every console variable the advanced panel owns, so a value left over from
     * an older preset or hand-edited in-game gets dropped and re-appended rather
     * than sitting above the new block and quietly winning. Built from the same
     * catalogue the panel renders from, so adding a setting there is enough --
     * there is no second list to forget.
     */
    private static final java.util.Set<String> PANEL_MANAGED_KEYS = new java.util.HashSet<>(
            GraphicsOptions.allKeys());

    // Full-aspect values per graphics preset. Key names verified against
    // xrRender_console.cpp console commands and their min/max ranges.
    // Texture quality: r__tf_aniso (filtering) + r2_tf_mipbias (detail).
    // Draw distance: r2_ssa_lod_a/b (object cull) + r2_sun_far.
    // Model quality: r__geometry_lod + rs_skeleton_update (lower = smoother).
    private static java.util.Map<String, String[][]> presetAspectSettings() {
        java.util.Map<String, String[][]> m = new java.util.LinkedHashMap<>();
        String[][] potato = {
            {"r__tf_aniso", "1"}, {"r2_tf_mipbias", "1.0"},
            {"r__geometry_lod", "0.5"}, {"rs_skeleton_update", "32"},
            {"r2_ssa_lod_a", "32"}, {"r2_ssa_lod_b", "32"},
            {"r__detail_density", "0.3"},
            {"r2_smap_size", "512"}, {"r2_sun_far", "60"},
        };
        String[][] minimum = {
            {"r__tf_aniso", "2"}, {"r2_tf_mipbias", "0.5"},
            {"r__geometry_lod", "0.6"}, {"rs_skeleton_update", "24"},
            {"r2_ssa_lod_a", "32"}, {"r2_ssa_lod_b", "32"},
            {"r__detail_density", "0.3"},
            {"r2_smap_size", "512"}, {"r2_sun_far", "70"},
        };
        String[][] low = {
            {"r__tf_aniso", "4"}, {"r2_tf_mipbias", "0"},
            {"r__geometry_lod", "0.75"}, {"rs_skeleton_update", "16"},
            {"r2_ssa_lod_a", "48"}, {"r2_ssa_lod_b", "40"},
            {"r__detail_density", "0.45"},
            {"r2_smap_size", "1024"}, {"r2_sun_far", "80"},
        };
        String[][] balanced = {
            {"r__tf_aniso", "4"}, {"r2_tf_mipbias", "0"},
            {"r__geometry_lod", "0.9"}, {"rs_skeleton_update", "10"},
            {"r2_ssa_lod_a", "64"}, {"r2_ssa_lod_b", "48"},
            {"r__detail_density", "0.6"},
            {"r2_smap_size", "2048"}, {"r2_sun_far", "100"},
        };
        String[][] high = {
            {"r__tf_aniso", "8"}, {"r2_tf_mipbias", "0"},
            {"r__geometry_lod", "1.0"}, {"rs_skeleton_update", "8"},
            {"r2_ssa_lod_a", "64"}, {"r2_ssa_lod_b", "56"},
            {"r__detail_density", "0.75"},
            {"r2_smap_size", "2048"}, {"r2_sun_far", "120"},
        };
        String[][] extreme = {
            {"r__tf_aniso", "16"}, {"r2_tf_mipbias", "0"},
            {"r__geometry_lod", "1.25"}, {"rs_skeleton_update", "4"},
            {"r2_ssa_lod_a", "96"}, {"r2_ssa_lod_b", "64"},
            {"r__detail_density", "0.9"},
            {"r2_smap_size", "3072"}, {"r2_sun_far", "150"},
        };
        m.put("potato", potato);
        m.put("minimum", minimum);
        m.put("low", low);
        m.put("balanced", balanced);
        m.put("high", high);
        m.put("extreme", extreme);
        return m;
    }

    private static boolean isManagedGraphicsKey(String trimmedLine) {
        for (String key : MANAGED_GRAPHICS_KEYS) {
            if (trimmedLine.equals(key)
                    || trimmedLine.startsWith(key + " ")
                    || trimmedLine.startsWith(key + "\t")) {
                return true;
            }
        }
        // Panel keys match the "cv value" shape, so test them the same way.
        for (String key : PANEL_MANAGED_KEYS) {
            if (trimmedLine.equals(key)
                    || trimmedLine.startsWith(key + " ")
                    || trimmedLine.startsWith(key + "\t")) {
                return true;
            }
        }
        return false;
    }

    // The launcher rewrites graphics keys in user.ltx ONLY when the
    // launcher-side selection changed since the last launch (or on first
    // run). Otherwise settings tweaked inside the game are left alone —
    // previously every launch wiped them back to the spinner values.
    private void updateUserLtxSettingsIfChanged(String modePathStr, String diff,
            boolean noShadows, boolean dLights, boolean noSun, boolean fastDxt,
            String graphicsPreset, int resW, int resH) {
        if ("none".equals(graphicsPreset)) {
            if (mGfxOverrides.isEmpty()) {
                AppLog.i("Launcher", "Graphics preset is 'none', leaving user.ltx alone (set in game)");
            } else {
                // Overrides the user set by hand still mean something, but
                // "none" is a promise not to reorganise the file -- so append
                // just those lines and leave the rest, including _preset.
                appendGraphicsOverridesOnly(modePathStr);
            }
            return;
        }
        // Bump when a preset's default values change, so the signature differs and the
        // new defaults actually reach user.ltx. Without this, changing what a
        // preset means left every existing install on the old values forever --
        // the spinners showed one thing and the engine ran another.
        final String gfxDefaultsVersion = "v3-advanced-panel";
        String sig = gfxDefaultsVersion + "|fps=" + currentFpsLimit() + "|" + graphicsPreset + "|" + resW + "x" + resH + "|"
                + noShadows + "|" + dLights + "|" + noSun + "|" + fastDxt + "|" + diff + "|" + graphicsOverridesSignature();
        String key = "applied_gfx_signature";
        String prev = mPrefs.getString(key, null);
        File probe = new File(new File(modePathStr, "_appdata_"), "user.ltx");
        if (sig.equals(prev) && probe.exists()) {
            AppLog.i("Launcher", "Graphics selection unchanged, keeping in-game user.ltx");
            return;
        }
        updateUserLtxSettings(modePathStr, diff, noShadows, dLights, noSun, fastDxt, graphicsPreset, resW, resH);
        mPrefs.edit().putString(key, sig).apply();
    }

    // Resolution is not a graphics-preset concern and must not be skipped when
    // the preset is "none": that early return left the resolution spinner
    // controlling nothing at all, so every option produced the same image.
    private void applyRenderScale(String modePathStr, int resW, int resH) {
        if (modePathStr == null || modePathStr.isEmpty()) return;
        File target = findUserLtx(modePathStr);
        if (target == null) return;
        try {
            DisplayMetrics metrics = new DisplayMetrics();
            getWindowManager().getDefaultDisplay().getRealMetrics(metrics);
            int screenW = Math.max(metrics.widthPixels, metrics.heightPixels);
            int screenH = Math.min(metrics.widthPixels, metrics.heightPixels);
            if (screenW <= 0 || screenH <= 0) return;
            int targetW = (resW > 0) ? resW : screenW;
            int targetH = (resH > 0) ? resH : screenH;
            float scale = Math.min((float) targetW / (float) screenW, (float) targetH / (float) screenH);
            scale = Math.max(0.3f, Math.min(1.0f, scale));
            String value = String.format(java.util.Locale.US, "%.2f", scale);

            java.util.List<String> lines = new java.util.ArrayList<>();
            boolean replaced = false;
            for (String line : java.nio.file.Files.readAllLines(target.toPath())) {
                if (line.trim().startsWith("render_scale")) {
                    lines.add("render_scale " + value);
                    replaced = true;
                } else {
                    lines.add(line);
                }
            }
            if (!replaced) {
                lines.add("render_scale " + value);
            }
            java.nio.file.Files.write(target.toPath(), lines);
            AppLog.i("Launcher", "Render scale " + value + " (" + targetW + "x" + targetH
                    + " internal on a " + screenW + "x" + screenH + " panel) -> " + target.getName());
        } catch (Exception e) {
            AppLog.e("Launcher", "Failed to apply render scale: " + e.getMessage());
        }
    }

    /**
     * Writes the advanced overrides into user.ltx without disturbing anything
     * else, for the "None (set in game)" preset.
     *
     * <p>"None" is the user's way of saying the launcher must not manage their
     * graphics file. Running the normal path here would strip every managed key
     * -- including the {@code _preset} line, which is never re-added because
     * there is no preset -- so simply touching one slider would silently reset
     * everything the user had arranged in game. So this appends only: an
     * override is written if its cv is absent, otherwise the existing line is
     * left exactly where the user put it.
     */
    private void appendGraphicsOverridesOnly(String pathStr) {
        if (pathStr == null || pathStr.isEmpty() || mGfxOverrides.isEmpty()) return;
        try {
            File appDataDir = new File(pathStr, "_appdata_");
            if (!appDataDir.exists()) appDataDir.mkdirs();
            File target = findUserLtx(pathStr);
            if (target == null) return;

            java.util.List<String> lines = target.exists()
                    ? new java.util.ArrayList<>(java.nio.file.Files.readAllLines(target.toPath()))
                    : new java.util.ArrayList<>(java.util.Arrays.asList("renderer renderer_rgl"));

            java.util.Set<String> present = new java.util.HashSet<>();
            for (String l : lines) {
                String t = l.trim();
                int sp = t.indexOf(' ');
                if (sp > 0) present.add(t.substring(0, sp));
            }

            int added = 0;
            for (java.util.Map.Entry<String, String> e : mGfxOverrides.entrySet()) {
                GraphicsOptions.Opt o = GraphicsOptions.find(e.getKey());
                if (o == null || present.contains(e.getKey())) continue;
                lines.add(e.getKey() + " " + e.getValue());
                added++;
            }
            if (added == 0) {
                AppLog.i("Launcher", "Advanced overrides already present in user.ltx, nothing written");
                return;
            }
            java.nio.file.Files.write(target.toPath(), lines);
            AppLog.i("Launcher", "Advanced graphics: appended " + added
                    + " override(s) to user.ltx, preset untouched");
        } catch (Exception e) {
            AppLog.e("Launcher", "Could not append graphics overrides: " + e.getMessage());
        }
    }

    private static File findUserLtx(String pathStr) {
        File appDataDir = new File(pathStr, "_appdata_");
        File[] candidates = new File[] {
            new File(appDataDir, "user.ltx"),
            new File(pathStr, "appdata/user.ltx"),
            new File(pathStr, "user.ltx")
        };
        for (File f : candidates) {
            if (f.exists()) return f;
        }
        return null;
    }

    private long totalRamGb() {
        try {
            android.app.ActivityManager am =
                    (android.app.ActivityManager) getSystemService(android.content.Context.ACTIVITY_SERVICE);
            if (am == null) return 0;
            android.app.ActivityManager.MemoryInfo mi = new android.app.ActivityManager.MemoryInfo();
            am.getMemoryInfo(mi);
            return mi.totalMem / (1024L * 1024L * 1024L);
        } catch (Exception e) {
            return 0;
        }
    }

    /**
     * Stable text for the current set of advanced overrides, mixed into the
     * "should user.ltx be rewritten" signature. Without it, nudging a slider
     * changed nothing on disk: the signature was still equal to last launch's,
     * so the launcher left user.ltx alone and the setting was lost.
     */
    private String graphicsOverridesSignature() {
        if (mGfxOverrides.isEmpty()) return "none";
        StringBuilder sb = new StringBuilder();
        for (java.util.Map.Entry<String, String> e : mGfxOverrides.entrySet()) {
            sb.append(e.getKey()).append('=').append(e.getValue()).append(';');
        }
        return sb.toString();
    }

    private int currentFpsLimit() {
        if (mSpinnerFpsLimit != null && mSpinnerFpsLimit.getSelectedItem() instanceof FpsLimitItem)
            return ((FpsLimitItem) mSpinnerFpsLimit.getSelectedItem()).value;
        return 501;
    }

    private void updateUserLtxSettings(String pathStr, String diff, boolean noShadows, boolean dLights, boolean noSun, boolean fastDxt, String graphicsPreset, int resW, int resH) {
        if (pathStr == null || pathStr.isEmpty()) return;
        try {
            File appDataDir = new File(pathStr, "_appdata_");
            if (!appDataDir.exists()) {
                appDataDir.mkdirs();
            }

            File[] candidates = new File[] {
                new File(appDataDir, "user.ltx"),
                new File(pathStr, "appdata/user.ltx"),
                new File(pathStr, "user.ltx")
            };

            File targetFile = candidates[0];
            for (File f : candidates) {
                if (f.exists()) {
                    targetFile = f;
                    break;
                }
            }

            java.util.Map<String, String> settings = new java.util.LinkedHashMap<>();
            // _preset must come first: it loads rspec_*.ltx, lines below override it.
            settings.put("_preset", presetTokenForId(graphicsPreset));
            // Full-aspect values for this preset (texture quality, draw
            // distance, model quality...). Explicit sun/light checkbox
            // choices below still win over these.
            String[][] aspects = presetAspectSettings().get(graphicsPreset);
            if (aspects != null) {
                for (String[] kv : aspects) {
                    settings.put(kv[0], kv[1]);
                }
            }
            if (diff != null && !diff.isEmpty()) {
                settings.put("g_game_difficulty", diff);
            }
            // Fast CPU DXT decode (bcdec); managed so the checkbox state
            // always matches the engine, like the other graphics keys.
            settings.put("r__fast_dxt", fastDxt ? "1" : "0");
            if (mSpinnerFpsLimit != null && mSpinnerFpsLimit.getSelectedItem() instanceof FpsLimitItem) {
                int fps = ((FpsLimitItem) mSpinnerFpsLimit.getSelectedItem()).value;
                settings.put("rs_fps_limit", String.valueOf(fps));
                settings.put("rs_fps_limit_in_menu", String.valueOf(fps));
                mPrefs.edit().putInt("fps_limit", fps).apply();
            }
            // On Android the window is always the panel size; the engine renders the 3D
            // into a smaller FBO and stretches it over the whole window in
            // CHW::Present(). vid_mode cannot do this: its tokens are built as
            // "%ux%u (%dHz)" from SDL's display modes, so a bare "1230x540"
            // matches nothing and the setting is silently ignored -- which is
            // why every option used to look identical. render_scale is the
            // supported knob, so derive it from the chosen width.
            {
                DisplayMetrics metrics = new DisplayMetrics();
                getWindowManager().getDefaultDisplay().getRealMetrics(metrics);
                int screenW = Math.max(metrics.widthPixels, metrics.heightPixels);
                int screenH = Math.min(metrics.widthPixels, metrics.heightPixels);
                int targetW = (resW > 0) ? resW : screenW;
                int targetH = (resH > 0) ? resH : screenH;
                if (screenW > 0 && screenH > 0) {
                    float scale = Math.min((float) targetW / (float) screenW,
                                           (float) targetH / (float) screenH);
                    if (scale > 1.0f) {
                        scale = 1.0f;
                    }
                    if (scale < 0.3f) {
                        scale = 0.3f;
                    }
                    settings.put("render_scale", String.format(java.util.Locale.US, "%.2f", scale));
                    AppLog.i("Launcher", "Render scale " + scale + " (" + targetW + "x" + targetH
                            + " internal on a " + screenW + "x" + screenH + " panel)");
                }
            }
            boolean sunOff = noSun || noShadows || !dLights;
            if (sunOff) {
                settings.put("r2_sun", "off");
            } else {
                settings.put("r2_sun", "on");
            }
            if (noShadows) {
                settings.put("r2_sun_details", "off");
                settings.put("r__actor_shadow", "off");
            } else {
                settings.put("r2_sun_details", "on");
                settings.put("r__actor_shadow", "on");
            }
            if (!dLights) {
                settings.put("r2_volumetric_lights", "off");
                // CMD4(CCC_Float, "r2_slight_fade", &ps_r2_slight_fade, .2f, 1.f)
                // rejects anything below 0.2 with "~ Invalid syntax in call to
                // 'r2_slight_fade'", so an out-of-range value here silently did
                // nothing and left the preset's own value in place.
                settings.put("r2_slight_fade", "0.2");
                // Baked lightmaps only: no sun pass, no dynamic lights, no
                // dynamic shadow maps. The single biggest lighting win there is
                // on a mobile GPU.
                settings.put("r2_static_lighting", "1");
            } else {
                settings.put("r2_slight_fade", "0.5");
                // Call of Pripyat / Clear Sky need the torch, muzzle flashes
                // and anomaly glow, so give the light pass back.
                settings.put("r2_static_lighting", "0");
            }
            if ("potato".equals(graphicsPreset)) {
                for (String[] kv : POTATO_EXTRA_SETTINGS) {
                    // Don't stomp explicit sun/light choices made above.
                    if (!settings.containsKey(kv[0])) {
                        settings.put(kv[0], kv[1]);
                    }
                }
            }

            // Advanced-panel overrides are applied last, so they win. They do not
            // need a special position, though: `settings` is a LinkedHashMap and
            // every cv in it appears exactly once, so put() on a key the preset
            // already set replaces that value in place rather than adding a
            // second line. Either way the override is the only one the engine
            // sees, which is stronger than relying on line order -- user.ltx
            // applies top to bottom, and a duplicate line would just make the
            // file harder to read.
            if (!mGfxOverrides.isEmpty()) {
                int applied = 0;
                int rejected = 0;
                for (java.util.Map.Entry<String, String> e : mGfxOverrides.entrySet()) {
                    GraphicsOptions.Opt o = GraphicsOptions.find(e.getKey());
                    if (o == null) continue;
                    String v = e.getValue();
                    // Last line of defence against a value the engine would
                    // reject with "Invalid syntax in call to ..." and then
                    // silently ignore. Only a plain number can be range-checked
                    // here; mask and token values come straight from the
                    // engine's own token table, so they are always well-formed.
                    if (o.kind == GraphicsOptions.SLIDER) {
                        try {
                            float num = Float.parseFloat(v);
                            if (num < o.min || num > o.max) {
                                rejected++;
                                AppLog.e("Launcher", "Ignoring out-of-range " + o.cv + "=" + v
                                        + " (allowed " + o.min + ".." + o.max + ")");
                                continue;
                            }
                        } catch (NumberFormatException ex) {
                            rejected++;
                            continue;
                        }
                    }
                    settings.put(o.cv, v);
                    applied++;
                }
                AppLog.i("Launcher", "Advanced graphics: " + applied + " override(s) applied on top of preset '"
                        + graphicsPreset + "'" + (rejected > 0 ? ", " + rejected + " rejected" : ""));
            }

            // NOTE: deliberately NOT writing "load_last_save" into user.ltx any
            // more. It made every start silently load a save before the main
            // menu appeared, and the resulting CCC_LoadLastSave -> M_LOAD_GAME
            // -> Game:QuickLoad chain restarted the ALife simulator while the
            // previous one was still alive, which ended in
            // "FATAL ERROR ... application is aborting" inside
            // CALifeSimulator's constructor. The in-game main menu already has
            // a working "Load game" button for this.

            java.util.List<String> lines = new java.util.ArrayList<>();
            java.util.Set<String> updatedKeys = new java.util.HashSet<>();

            if (targetFile.exists()) {
                try (java.io.BufferedReader reader = new java.io.BufferedReader(new java.io.FileReader(targetFile))) {
                    String line;
                    while ((line = reader.readLine()) != null) {
                        String trimmed = line.trim();
                        if (isManagedGraphicsKey(trimmed)) {
                            continue;
                        }
                        boolean replaced = false;
                        for (java.util.Map.Entry<String, String> entry : settings.entrySet()) {
                            if (trimmed.startsWith(entry.getKey() + " ")) {
                                lines.add(entry.getKey() + " " + entry.getValue());
                                updatedKeys.add(entry.getKey());
                                replaced = true;
                                break;
                            }
                        }
                        if (!replaced) {
                            lines.add(line);
                        }
                    }
                }
            } else {
                lines.add("renderer renderer_rgl");
            }

            for (java.util.Map.Entry<String, String> entry : settings.entrySet()) {
                if (!updatedKeys.contains(entry.getKey())) {
                    lines.add(entry.getKey() + " " + entry.getValue());
                }
            }

            boolean hasQuickSave = false;
            boolean hasQuickLoad = false;
            boolean hasQuit = false;
            boolean hasMedkit = false;
            boolean hasBandage = false;
            boolean hasLookoutL = false;
            boolean hasLookoutR = false;
            boolean hasWpn1 = false, hasWpn2 = false, hasWpn3 = false, hasWpn4 = false, hasWpn5 = false, hasWpn6 = false;

            for (String l : lines) {
                String tl = l.trim();
                if (tl.startsWith("bind quick_save ") || tl.startsWith("bind_sec quick_save ")) hasQuickSave = true;
                if (tl.startsWith("bind quick_load ") || tl.startsWith("bind_sec quick_load ")) hasQuickLoad = true;
                if (tl.startsWith("bind quit ") || tl.startsWith("bind_sec quit ")) hasQuit = true;
                if (tl.startsWith("bind use_medkit ") || tl.startsWith("bind_sec use_medkit ")) hasMedkit = true;
                if (tl.startsWith("bind use_bandage ") || tl.startsWith("bind_sec use_bandage ")) hasBandage = true;
                if (tl.startsWith("bind llookout ") || tl.startsWith("bind_sec llookout ")) hasLookoutL = true;
                if (tl.startsWith("bind rlookout ") || tl.startsWith("bind_sec rlookout ")) hasLookoutR = true;
                if (tl.startsWith("bind wpn_1 ") || tl.startsWith("bind_sec wpn_1 ")) hasWpn1 = true;
                if (tl.startsWith("bind wpn_2 ") || tl.startsWith("bind_sec wpn_2 ")) hasWpn2 = true;
                if (tl.startsWith("bind wpn_3 ") || tl.startsWith("bind_sec wpn_3 ")) hasWpn3 = true;
                if (tl.startsWith("bind wpn_4 ") || tl.startsWith("bind_sec wpn_4 ")) hasWpn4 = true;
                if (tl.startsWith("bind wpn_5 ") || tl.startsWith("bind_sec wpn_5 ")) hasWpn5 = true;
                if (tl.startsWith("bind wpn_6 ") || tl.startsWith("bind_sec wpn_6 ")) hasWpn6 = true;
            }
            if (!hasQuickSave) {
                lines.add("bind quick_save kF6");
                lines.add("bind_sec quick_save kF5");
            }
            if (!hasQuickLoad) {
                lines.add("bind quick_load kF7");
                lines.add("bind_sec quick_load kF9");
            }
            if (!hasQuit) {
                lines.add("bind quit kESCAPE");
            }
            if (!hasMedkit) {
                lines.add("bind use_medkit kLBRACKET");
            }
            if (!hasBandage) {
                lines.add("bind use_bandage kRBRACKET");
            }
            if (!hasLookoutL) {
                lines.add("bind llookout kQ");
            }
            if (!hasLookoutR) {
                lines.add("bind rlookout kE");
            }
            if (!hasWpn1) lines.add("bind wpn_1 k1");
            if (!hasWpn2) lines.add("bind wpn_2 k2");
            if (!hasWpn3) lines.add("bind wpn_3 k3");
            if (!hasWpn4) lines.add("bind wpn_4 k4");
            if (!hasWpn5) lines.add("bind wpn_5 k5");
            if (!hasWpn6) lines.add("bind wpn_6 k6");

            try (java.io.BufferedWriter writer = new java.io.BufferedWriter(new java.io.FileWriter(targetFile))) {
                for (String l : lines) {
                    writer.write(l);
                    writer.newLine();
                }
            }
        } catch (Exception ignored) {}
    }

    // ---------------------------------------------------------------------
    // The donation shop.
    //
    // There is no payment here and there never will be: the project is GPL and
    // nothing in it is for sale. The whole screen exists because a launcher
    // with one dead menu is funnier than a launcher without one. Every button
    // ends in the same place, and no code path leaves this method.
    // ---------------------------------------------------------------------

    private static final String[] SHOP_ITEMS = {
            "S.T.A.L.K.E.R. Starter Pack          500 ₽\nдаёт: ничего",
            "Golden Detector                     1500 ₽\nдаёт: красивая картинка детектора",
            "Mega Salary Mod                     3000 ₽\nдаёт: зарплата та же",
            "Remove the Grass                    1200 ₽\nдаёт: трава останется",
            "Suppression                        10000 ₽\nдаёт: аномалии как были",
            "Vote for the Project                100 ₽\nдаёт: уважение",
    };

    private static final String[] SHOP_REPLIES = {
            "Списано 500 ₽. Не списано ни одной — платёжных систем в этом приложении нет.",
            "Детектор куплен. Он по-прежнему пищит на Аномалиях, но теперь с доставкой.",
            "Мод зарплаты применён. Зарплата не изменилась.",
            "Трава удалена на 0%. Против 0%. Разница не ощущается.",
            "Подавление куплено. Аномалии даже не заметили.",
            "Голос учтён. Вклад в репозиторий по-прежнему можно сделать бесплатно.",
    };

    private void showDonationShop() {
        AppLog.i("Launcher", "Donation shop opened (joke, no payments exist)");

        new AlertDialog.Builder(this)
                .setTitle("DONATION SHOP")
                .setMessage("Всё это не работает и ничего не стоит.\n\n"
                        + "Проект открытый, код под GPL, продавать тут нечего. "
                        + "Магазин существует исключительно потому, что без него лаунчер выглядит скучно.")
                .setItems(SHOP_ITEMS, (d, which) -> showPurchaseReceipt(which))
                .setNegativeButton("CLOSE", null)
                .show();
    }

    private void showPurchaseReceipt(int which) {
        new AlertDialog.Builder(this)
                .setTitle("ПОКУПКА")
                .setMessage(SHOP_REPLIES[which])
                .setPositiveButton("OK", null)
                .setNeutralButton("КУПИТЬ ЕЩЁ", (d, w) -> showDonationShop())
                .show();
    }

    private void openFolderPicker() {
        try {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
            startActivityForResult(intent, BROWSE_FOLDER_REQUEST_CODE);
        } catch (Exception e) {
            Toast.makeText(this, "Failed to open folder picker", Toast.LENGTH_SHORT).show();
        }
    }

    private void openZipPicker() {
        try {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            // "application/zip" is not reported by every file manager, so accept
            // the generic octet-stream and *.zip as well, otherwise the picker
            // shows an empty list on some devices.
            intent.setType("*/*");
            intent.putExtra(Intent.EXTRA_MIME_TYPES,
                    new String[] { "application/zip", "application/x-zip-compressed",
                                    "application/octet-stream", "application/x-zip" });
            startActivityForResult(intent, IMPORT_ZIP_REQUEST_CODE);
        } catch (Exception e) {
            Toast.makeText(this, "Failed to open the ZIP picker", Toast.LENGTH_SHORT).show();
        }
    }

    // A stock Monolith distribution is 4+ GB, so the import runs on a worker
    // thread with a progress dialog; doing it on the UI thread would freeze the
    // launcher for the whole unpack and the user could only kill it blind.
    private void startZipImport(Uri uri) {
        final String basePath = mEditGamePath.getText().toString().trim();
        if (basePath.isEmpty()) {
            Toast.makeText(this, "Set the game folder first", Toast.LENGTH_SHORT).show();
            return;
        }
        final File baseDir = new File(basePath);

        AppLog.i("ZipImport", "Import requested: " + uri + " -> " + baseDir.getAbsolutePath());

        final ProgressBar bar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        bar.setMax(100);
        final TextView label = new TextView(this);
        label.setText("Reading archive...");
        label.setTextSize(11);
        label.setPadding(30, 20, 30, 8);
        final LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.addView(label);
        box.addView(bar);

        mZipImporter = new ZipImporter();
        final ZipImporter importer = mZipImporter;

        mImportProgressDialog = new AlertDialog.Builder(this)
                .setTitle("Importing game")
                .setView(box)
                .setCancelable(false)
                .setNegativeButton("Cancel", (d, w) -> importer.cancel())
                .create();

        final long[] total = { 0 };
        final long[] lastPost = { 0 };

        new Thread(() -> importer.run(this, uri, baseDir, new ZipImporter.Callback() {
            @Override
            public void onStart(String zipName, int usableBytesEstimate) {
                runOnUiThread(() -> {
                    total[0] = usableBytesEstimate;
                    label.setText("Scanning " + zipName + "...");
                });
            }

            @Override
            public void onProgress(String currentFile, long bytesDone, long bytesTotal) {
                final long now = System.currentTimeMillis();
                if (now - lastPost[0] < 100) {
                    return;
                }
                lastPost[0] = now;
                final int pct = bytesTotal > 0 ? (int) (bytesDone * 100 / bytesTotal) : 0;
                final String line = currentFile + "\n"
                        + String.format(java.util.Locale.US, "%.2f / %.2f GB (%d%%)",
                        bytesDone / 1073741824.0, bytesTotal / 1073741824.0, pct);
                runOnUiThread(() -> {
                    bar.setProgress(pct);
                    label.setText(line);
                });
            }

            @Override
            public void onFinished(ZipImporter.Result result) {
                runOnUiThread(() -> {
                    dismissImportDialog();
                    StringBuilder sb = new StringBuilder();
                    sb.append("Imported ").append(result.filesWritten).append(" files (")
                      .append(String.format(java.util.Locale.US, "%.2f GB",
                              result.bytesWritten / 1073741824.0)).append(")");
                    if (result.filesSkipped > 0) {
                        sb.append(", ").append(result.filesSkipped).append(" already present");
                    }
                    if (result.filesJunk > 0) {
                        sb.append(", ").append(result.filesJunk)
                          .append(" not game content (Windows binaries, saves)");
                    }
                    if (result.filesFailed > 0) {
                        // A damaged archive used to abort the whole import and
                        // say "invalid block type", which named nothing. Now the
                        // game is usable and the missing files are listed, so
                        // the user knows what to fetch again.
                        sb.append("\n\nCould not read ").append(result.filesFailed)
                          .append(" file(s) -- the archive is damaged at these entries:")
                          .append("\n\n").append(String.join("\n", result.failedEntries));
                        if (result.filesFailed > result.failedEntries.size()) {
                            sb.append("\n...and ")
                              .append(result.filesFailed - result.failedEntries.size())
                              .append(" more (see the log)");
                        }
                        sb.append("\n\nEverything else was imported. Re-download the archive "
                                + "to get these files.");
                    }
                    AppLog.i("ZipImport", sb.toString());
                    // The unpacked tree carries the distribution's own
                    // gamedata/ overlay (possibly from a different Monolith
                    // build). Tell the game to overwrite those with the overlay
                    // shipped in this APK on the next start.
                    getSharedPreferences(PREFS_NAME, MODE_PRIVATE)
                            .edit().putBoolean("force_overlay_refresh", true).apply();
                    // The import brought textures the previous conversion run
                    // never saw: convert them on the next start.
                    TextureCache.invalidate(new File(mEditGamePath.getText().toString().trim()));
                    checkGamePathStatus();
                    new AlertDialog.Builder(LauncherActivity.this)
                            .setTitle("Import finished")
                            .setMessage(sb.toString())
                            .setPositiveButton("OK", null)
                            .show();
                });
            }

            @Override
            public void onFailed(String message, Throwable cause) {
                AppLog.e("ZipImport", "Import failed: " + message, cause);
                runOnUiThread(() -> {
                    dismissImportDialog();
                    new AlertDialog.Builder(LauncherActivity.this)
                            .setTitle("Import failed")
                            .setMessage(message != null && !message.isEmpty()
                                    ? message : String.valueOf(cause))
                            .setPositiveButton("OK", null)
                            .show();
                });
            }
        }), "monolith-zip-import").start();
    }

    private void dismissImportDialog() {
        if (mImportProgressDialog != null) {
            mImportProgressDialog.dismiss();
            mImportProgressDialog = null;
        }
    }

    @Override
    protected void onDestroy() {
        // A 4 GB unpack must not keep writing into a folder nobody is looking at.
        if (mZipImporter != null) {
            mZipImporter.cancel();
        }
        dismissImportDialog();
        super.onDestroy();
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == TEXTURE_PREP_REQUEST_CODE) {
            Intent pending = mPendingGameIntent;
            mPendingGameIntent = null;
            final boolean awaited = mPendingStartAwaited;
            mPendingStartAwaited = false;

            if (resultCode == RESULT_CANCELED
                    && (data == null || !data.hasExtra(TexPrepActivity.EXTRA_NATIVE_RESULT))) {
                // The preparation process went away (killed or crashed) without
                // an answer. That must not block the game: the renderer decodes
                // the original .dds files on the CPU in that case.
                AppLog.w("Launcher", "Texture preparation did not answer, starting with the original textures");
                Toast.makeText(this, "Textures were not converted - starting with the original ones",
                        Toast.LENGTH_LONG).show();
            } else if (resultCode == RESULT_CANCELED) {
                AppLog.i("Launcher", "Texture preparation cancelled by the user");
                Toast.makeText(this, "Texture preparation cancelled", Toast.LENGTH_SHORT).show();
                return;
            } else if (resultCode == TexPrepActivity.RESULT_FAILED) {
                int nativeResult = data != null
                        ? data.getIntExtra(TexPrepActivity.EXTRA_NATIVE_RESULT, TexPrepper.RESULT_ERROR)
                        : TexPrepper.RESULT_ERROR;
                AppLog.w("Launcher", "Texture preparation did not finish (result " + nativeResult
                        + "), starting the game with the original textures");
                Toast.makeText(this, "Textures were not converted - starting with the original ones",
                        Toast.LENGTH_LONG).show();
            } else {
                AppLog.i("Launcher", "Texture preparation finished");
            }

            if (pending != null) {
                startActivity(pending);
            } else if (awaited) {
                // The launcher was restarted while the preparation ran in its
                // own process (its intent cannot be kept): the marker is on
                // disk now, so launchGame goes straight to the game.
                launchGame(mPendingStartIsNewGame);
            }
            return;
        }
        if (requestCode == IMPORT_ZIP_REQUEST_CODE) {
            if (resultCode == RESULT_OK && data != null && data.getData() != null) {
                startZipImport(data.getData());
            }
            return;
        }
        if (requestCode == BROWSE_FOLDER_REQUEST_CODE && resultCode == RESULT_OK && data != null) {
            Uri treeUri = data.getData();
            if (treeUri != null) {
                String path = getPathFromTreeUri(treeUri);
                if (path != null && !path.isEmpty()) {
                    mEditGamePath.setText(path);
                    checkGamePathStatus();
                }
            }
        }
    }

    private String getPathFromTreeUri(Uri treeUri) {
        try {
            String docId = android.provider.DocumentsContract.getTreeDocumentId(treeUri);
            if (docId != null) {
                String[] split = docId.split(":");
                if (split.length > 0) {
                    String type = split[0];
                    String relativePath = split.length > 1 ? split[1] : "";
                    if ("primary".equalsIgnoreCase(type)) {
                        return Environment.getExternalStorageDirectory() + (relativePath.isEmpty() ? "" : "/" + relativePath);
                    } else {
                        return "/storage/" + type + (relativePath.isEmpty() ? "" : "/" + relativePath);
                    }
                }
            }
        } catch (Exception ignored) {}
        return treeUri.getPath();
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, @NonNull String[] permissions, @NonNull int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode == PERMISSION_REQUEST_CODE) {
            checkGamePathStatus();
        }
    }

    public static class ResolutionItem {
        public final String title;
        public final int width;
        public final int height;

        public ResolutionItem(String title, int width, int height) {
            this.title = title;
            this.width = width;
            this.height = height;
        }

        @Override
        public String toString() {
            return title;
        }
    }

    private void setupResolutionSpinner() {
        mResolutionList.clear();

        DisplayMetrics metrics = new DisplayMetrics();
        getWindowManager().getDefaultDisplay().getRealMetrics(metrics);
        int screenW = Math.max(metrics.widthPixels, metrics.heightPixels);
        int screenH = Math.min(metrics.widthPixels, metrics.heightPixels);
        if (screenW <= 0) screenW = 1920;
        if (screenH <= 0) screenH = 1080;
        float aspect = (float) screenW / (float) screenH;

        // 1. Native resolution
        mResolutionList.add(new ResolutionItem("Native: " + screenW + "x" + screenH + " (Screen native)", 0, 0));

        // 2. Aspect-ratio matched resolutions (preserving full-width screen without stretching)
        if (Math.abs(aspect - (16.0f / 9.0f)) > 0.05f) {
            int w1080 = Math.round(1080 * aspect);
            int w720 = Math.round(720 * aspect);
            int w540 = Math.round(540 * aspect);
            mResolutionList.add(new ResolutionItem("1080p Screen (" + w1080 + "x1080)", w1080, 1080));
            mResolutionList.add(new ResolutionItem("720p Screen (" + w720 + "x720)", w720, 720));
            mResolutionList.add(new ResolutionItem("540p Screen (" + w540 + "x540)", w540, 540));
        }

        // 3. Standard fixed resolutions
        mResolutionList.add(new ResolutionItem("Full HD (1920x1080, 16:9)", 1920, 1080));
        mResolutionList.add(new ResolutionItem("720p (1280x720, 16:9)", 1280, 720));
        mResolutionList.add(new ResolutionItem("qHD (960x540, 16:9)", 960, 540));
        mResolutionList.add(new ResolutionItem("SVGA (800x600, 4:3)", 800, 600));
        mResolutionList.add(new ResolutionItem("VGA (640x480, 4:3)", 640, 480));

        mResolutionAdapter = new ArrayAdapter<>(
            this,
            R.layout.item_resolution_spinner,
            mResolutionList
        );
        mResolutionAdapter.setDropDownViewResource(R.layout.item_resolution_dropdown);
        mSpinnerResolution.setAdapter(mResolutionAdapter);
    }

    public static class GraphicsPresetItem {
        public final String title;
        public final String id;

        public GraphicsPresetItem(String title, String id) {
            this.title = title;
            this.id = id;
        }

        @Override
        public String toString() {
            return title;
        }
    }

    private void setupGraphicsPresetSpinner() {
        mGraphicsPresetList.clear();
        mGraphicsPresetList.add(new GraphicsPresetItem("None (set in game)", "none"));
        mGraphicsPresetList.add(new GraphicsPresetItem("Potato (max speed)", "potato"));
        mGraphicsPresetList.add(new GraphicsPresetItem("Minimum", "minimum"));
        mGraphicsPresetList.add(new GraphicsPresetItem("Low", "low"));
        mGraphicsPresetList.add(new GraphicsPresetItem("Balanced", "balanced"));
        mGraphicsPresetList.add(new GraphicsPresetItem("High", "high"));
        mGraphicsPresetList.add(new GraphicsPresetItem("Extreme", "extreme"));

        mGraphicsPresetAdapter = new ArrayAdapter<>(
            this,
            R.layout.item_resolution_spinner,
            mGraphicsPresetList
        );
        mGraphicsPresetAdapter.setDropDownViewResource(R.layout.item_resolution_dropdown);
        if (mSpinnerGraphicsPreset != null) {
            mSpinnerGraphicsPreset.setAdapter(mGraphicsPresetAdapter);
            // Picking a preset has to re-seed the graphics screen's sliders, or
            // they keep showing the previous preset's numbers while the engine
            // runs the new one.
            mSpinnerGraphicsPreset.setOnItemSelectedListener(
                    new android.widget.AdapterView.OnItemSelectedListener() {
                @Override public void onItemSelected(android.widget.AdapterView<?> p, View v, int pos, long id) {
                    onPresetChanged();
                }
                @Override public void onNothingSelected(android.widget.AdapterView<?> p) {}
            });
        }
    }

    public static class FpsLimitItem {
        public final String title;
        public final int value;

        public FpsLimitItem(String title, int value) {
            this.title = title;
            this.value = value;
        }

        @Override
        public String toString() {
            return title;
        }
    }

    // Frame cap. Uncapped first, because on a device that does not throttle the
    // extra frames are real; the capped entries exist for phones that do. A
    // Helio G99 uncapped runs ~37 fps until the SoC hits 78 C and the little
    // cores drop to 500 MHz, after which it decays to ~18; capped at 30 it has
    // idle time, stays cool and holds the rate.
    private void setupFpsLimitSpinner() {
        mFpsLimitList.clear();
        mFpsLimitList.add(new FpsLimitItem("Uncapped (max)", 501));
        mFpsLimitList.add(new FpsLimitItem("60 fps (coolest)", 60));
        mFpsLimitList.add(new FpsLimitItem("45 fps", 45));
        mFpsLimitList.add(new FpsLimitItem("30 fps (sustained)", 30));
        mFpsLimitList.add(new FpsLimitItem("25 fps", 25));
        mFpsLimitList.add(new FpsLimitItem("20 fps (coolest long runs)", 20));
        mFpsLimitList.add(new FpsLimitItem("15 fps (coolest)", 15));

        mFpsLimitAdapter = new ArrayAdapter<>(this, R.layout.item_resolution_spinner, mFpsLimitList);
        mFpsLimitAdapter.setDropDownViewResource(R.layout.item_resolution_dropdown);
        mSpinnerFpsLimit.setAdapter(mFpsLimitAdapter);

        final int saved = mPrefs.getInt("fps_limit", 501);
        for (int i = 0; i < mFpsLimitList.size(); i++) {
            if (mFpsLimitList.get(i).value == saved) {
                mSpinnerFpsLimit.setSelection(i);
                break;
            }
        }
    }

    public static class RenderBackendItem {
        public final String title;
        public final String id;

        public RenderBackendItem(String title, String id) {
            this.title = title;
            this.id = id;
        }

        @Override
        public String toString() {
            return title;
        }
    }

    /** Пункт списка выбора движка. */
    public static class EngineItem {
        public final String title;
        public final String id;

        public EngineItem(String title, String id) {
            this.title = title;
            this.id = id;
        }

        @Override
        public String toString() {
            return title;
        }
    }

    private void setupEngineSpinner() {
        mEngineList.clear();
        mEngineList.add(new EngineItem("Auto (Monolith, then openxray)", "auto"));
        mEngineList.add(new EngineItem("Monolith (Anomaly / CoP / CS / SoC)", "monolith"));
        mEngineList.add(new EngineItem("OpenXray (CoS / SoC)", "oxr"));

        mEngineAdapter = new ArrayAdapter<>(
            this,
            R.layout.item_resolution_spinner,
            mEngineList
        );
        mEngineAdapter.setDropDownViewResource(R.layout.item_resolution_dropdown);
        if (mSpinnerEngine != null) {
            mSpinnerEngine.setAdapter(mEngineAdapter);
            mSpinnerEngine.setOnItemSelectedListener(new android.widget.AdapterView.OnItemSelectedListener() {
                @Override
                public void onItemSelected(android.widget.AdapterView<?> parent, View view, int position, long id) {
                    updateEngineStatus();
                }
                @Override
                public void onNothingSelected(android.widget.AdapterView<?> parent) {}
            });
        }
    }

    /**
     * Показывает, какие движки реально лежат в APK: если выбран движок,
     * которого нет, лаунчер предупредит пользователя до запуска.
     */
    private void updateEngineStatus() {
        if (mTextEngineStatus == null || mSpinnerEngine == null) return;
        Object selected = mSpinnerEngine.getSelectedItem();
        if (!(selected instanceof EngineItem)) return;
        EngineItem item = (EngineItem) selected;
        if ("auto".equals(item.id)) {
            mTextEngineStatus.setVisibility(View.GONE);
            return;
        }
        boolean found = engineLibraryPresent(item.id);
        String libName = "monolith".equals(item.id) ? "libxrEngine.so" : "libxrEngine_" + item.id + ".so";
        mTextEngineStatus.setVisibility(View.VISIBLE);
        if (found) {
            mTextEngineStatus.setText("\u2713 " + libName + " найден в APK");
        } else {
            mTextEngineStatus.setText("\u26a0 " + libName + " нет в APK — движок не запустится");
        }
    }

    /**
     * Проверяет, есть ли в APK библиотека выбранного движка.
     * Имена: монолитный движок — libxrEngine.so, openxray — libxrEngine_oxr.so
     * (см. src/xr_3da/main.cpp: kEngineNames).
     */
    private boolean engineLibraryPresent(String engineId) {
        String libName = "monolith".equals(engineId) ? "libxrEngine.so" : "libxrEngine_" + engineId + ".so";
        try {
            String appLibDir = getApplicationInfo().nativeLibraryDir;
            if (appLibDir != null) {
                File f = new File(appLibDir, libName);
                if (f.exists()) return true;
            }
        } catch (Exception ignored) {}
        return false;
    }

    private void setupRenderBackendSpinner() {        mRenderBackendList.clear();
        mRenderBackendList.add(new RenderBackendItem("Native OpenGL ES", "native"));
        mRenderBackendList.add(new RenderBackendItem("OpenGL ES -> Vulkan (ANGLE)", "angle_vulkan"));
        mRenderBackendList.add(new RenderBackendItem("OpenGL ES -> OpenGL ES (ANGLE)", "angle_gles"));

        mRenderBackendAdapter = new ArrayAdapter<>(
            this,
            R.layout.item_resolution_spinner,
            mRenderBackendList
        );
        mRenderBackendAdapter.setDropDownViewResource(R.layout.item_resolution_dropdown);
        mSpinnerRenderBackend.setAdapter(mRenderBackendAdapter);

        mSpinnerRenderBackend.setOnItemSelectedListener(new android.widget.AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(android.widget.AdapterView<?> parent, View view, int position, long id) {
                updateRenderBackendStatus();
            }
            @Override
            public void onNothingSelected(android.widget.AdapterView<?> parent) {}
        });
    }

    private boolean isAngleAvailable() {
        try {
            String appLibDir = getApplicationInfo().nativeLibraryDir;
            if (appLibDir != null && new File(appLibDir, "libEGL_angle.so").exists()) {
                return true;
            }
        } catch (Exception ignored) {}
        String[] systemDirs = {
            "/apex/com.android.angle/lib64",
            "/system/lib64/egl",
            "/vendor/lib64/egl"
        };
        for (String dir : systemDirs) {
            if (new File(dir, "libEGL_angle.so").exists()) {
                return true;
            }
        }
        return false;
    }

    private void updateRenderBackendStatus() {
        if (mTextRenderBackendStatus == null || mSpinnerRenderBackend == null) return;
        Object selected = mSpinnerRenderBackend.getSelectedItem();
        if (selected instanceof RenderBackendItem) {
            RenderBackendItem item = (RenderBackendItem) selected;
            if ("angle_vulkan".equals(item.id) || "angle_gles".equals(item.id)) {
                mTextRenderBackendStatus.setVisibility(View.VISIBLE);
                if (isAngleAvailable()) {
                    mTextRenderBackendStatus.setText("✓ ANGLE libraries detected in APK");
                    mTextRenderBackendStatus.setTextColor(ContextCompat.getColor(this, R.color.status_green));
                } else {
                    mTextRenderBackendStatus.setText("⚠ ANGLE libraries not found in APK. Run scripts/build_angle.bat to build them (will fallback to Native).");
                    mTextRenderBackendStatus.setTextColor(ContextCompat.getColor(this, R.color.amber_primary));
                }
            } else {
                mTextRenderBackendStatus.setVisibility(View.GONE);
            }
        }
    }

    // --- профиль игры (Anomaly / GAMMA / Gunslinger / Lost Alpha / CoP / CS / SoC) ---

    String gamePathText() {
        return mEditGamePath != null ? mEditGamePath.getText().toString() : "";
    }

    void setGamePathText(String path) {
        if (mEditGamePath != null) {
            mEditGamePath.setText(path);
        }
    }

    /** Аргументы движка, зависящие от выбранного профиля игры. */
    String profileEngineArgs() {
        return mGameProfileBinder != null ? mGameProfileBinder.current().engineArgs() : "";
    }
}
