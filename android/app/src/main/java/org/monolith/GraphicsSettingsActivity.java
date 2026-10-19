package org.monolith;

import android.app.Activity;
import android.content.SharedPreferences;
import android.graphics.Typeface;
import android.os.Bundle;
import android.view.View;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.LinearLayout;
import android.widget.SeekBar;
import android.widget.Spinner;
import android.widget.TextView;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/**
 * Standalone graphics settings screen.
 *
 * <p>The preset spinner and the 41 individual controls used to live inline in
 * the launcher, which pushed the launch button 40 rows down a scrolling list.
 * They are the settings people actually open the app to change, so they get
 * their own screen and the launcher keeps a button plus a one-line summary.
 *
 * <p>Deliberately writes nothing but SharedPreferences. It stores the chosen
 * preset under {@code graphics_preset} and the hand-tuned settings as JSON
 * under {@code gfx_overrides} -- the exact keys, in the exact same
 * {@code SharedPreferences} file, the launcher already reads. The launcher
 * regenerates user.ltx at launch time from those, so a change made here takes
 * effect on the next start and behaves identically to one made on the launcher
 * screen. That keeps a single writer for user.ltx, which matters because the
 * launcher rewrites it wholesale based on a signature of the current settings
 * and two writers would fight over it.
 */
public class GraphicsSettingsActivity extends Activity {

    /** Same file the launcher uses -- see LauncherActivity.PREFS_NAME. */
    private static final String PREFS_NAME = "monolith_launcher_prefs";
    private static final String KEY_GFX_OVERRIDES = "gfx_overrides";
    private static final String KEY_GFX_PRESET = "graphics_preset";

    private SharedPreferences mPrefs;
    private Spinner mSpinnerPreset;
    private TextView mTextSummary;
    private LinearLayout mPanel;

    /** cv -> the control showing it, so a preset change can re-seed every row. */
    private final Map<String, View> mRows = new LinkedHashMap<>();
    /** Only sliders need their live value re-labelled; the rest show static text. */
    private final Map<String, TextView> mLabels = new LinkedHashMap<>();

    /** cv -> value the user set by hand. Entries equal to the preset are pruned. */
    private final Map<String, String> mOverrides = new LinkedHashMap<>();

    private final List<LauncherActivity.GraphicsPresetItem> mPresetList = new ArrayList<>();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_graphics_settings);

        mPrefs = getSharedPreferences(PREFS_NAME, MODE_PRIVATE);
        mSpinnerPreset = findViewById(R.id.spinner_graphics_preset);
        mTextSummary = findViewById(R.id.text_graphics_summary);
        mPanel = findViewById(R.id.layout_graphics_options);

        findViewById(R.id.btn_graphics_back).setOnClickListener(v -> finish());
        findViewById(R.id.btn_reset_graphics).setOnClickListener(v -> onResetClicked());

        loadOverrides();
        setupPresetSpinner();
        buildPanel();
        // setSelection during setup already fired, but sync unconditionally:
        // building the rows is what assigns their initial values.
        syncPanel();
    }

    @Override
    protected void onPause() {
        // The panel persists as the user drags, but a spinner that is dismissed
        // mid-selection, or the BACK swipe, can leave the newest choice unwritten.
        persistOverrides();
        persistPreset();
        super.onPause();
    }

    // ---------------------------------------------------------------- presets

    private void setupPresetSpinner() {
        mPresetList.clear();
        mPresetList.add(new LauncherActivity.GraphicsPresetItem("None (set in game)", "none"));
        mPresetList.add(new LauncherActivity.GraphicsPresetItem("Potato (max speed)", "potato"));
        mPresetList.add(new LauncherActivity.GraphicsPresetItem("Minimum", "minimum"));
        mPresetList.add(new LauncherActivity.GraphicsPresetItem("Low", "low"));
        mPresetList.add(new LauncherActivity.GraphicsPresetItem("Balanced", "balanced"));
        mPresetList.add(new LauncherActivity.GraphicsPresetItem("High", "high"));
        mPresetList.add(new LauncherActivity.GraphicsPresetItem("Extreme", "extreme"));

        ArrayAdapter<LauncherActivity.GraphicsPresetItem> ad =
                new ArrayAdapter<>(this, R.layout.item_resolution_dropdown, mPresetList);
        ad.setDropDownViewResource(R.layout.item_resolution_dropdown);
        mSpinnerPreset.setAdapter(ad);

        int index = 0;
        String saved = mPrefs.getString(KEY_GFX_PRESET, null);
        for (int i = 0; i < mPresetList.size(); i++) {
            if (mPresetList.get(i).id.equals(saved)) {
                index = i;
                break;
            }
        }
        mSpinnerPreset.setSelection(index);

        // Guarded so the programmatic setSelection above cannot be mistaken for
        // a user choice -- that one has to leave the panel following the preset,
        // not turn the preset's own values into overrides.
        mSpinnerPreset.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override public void onItemSelected(AdapterView<?> p, View v, int pos, long id) {
                syncPanel();
                persistPreset();
            }
            @Override public void onNothingSelected(AdapterView<?> p) {}
        });
    }

    private String currentPresetId() {
        if (mSpinnerPreset != null
                && mSpinnerPreset.getSelectedItem() instanceof LauncherActivity.GraphicsPresetItem) {
            return ((LauncherActivity.GraphicsPresetItem) mSpinnerPreset.getSelectedItem()).id;
        }
        return "balanced";
    }

    private void persistPreset() {
        if (!(mSpinnerPreset.getSelectedItem() instanceof LauncherActivity.GraphicsPresetItem)) return;
        LauncherActivity.GraphicsPresetItem item =
                (LauncherActivity.GraphicsPresetItem) mSpinnerPreset.getSelectedItem();
        mPrefs.edit().putString(KEY_GFX_PRESET, item.id).apply();
    }

    private void onResetClicked() {
        mOverrides.clear();
        persistOverrides();
        syncPanel();
        AppLog.i("GfxSettings", "Overrides cleared, back to preset defaults");
    }

    // -------------------------------------------------------------- overrides

    private void loadOverrides() {
        mOverrides.clear();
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
                    mOverrides.put(key, o.getString(key));
                }
            }
        } catch (Exception e) {
            AppLog.e("GfxSettings", "Could not read saved graphics overrides: " + e.getMessage());
        }
    }

    private void persistOverrides() {
        try {
            org.json.JSONObject o = new org.json.JSONObject();
            for (Map.Entry<String, String> e : mOverrides.entrySet()) {
                o.put(e.getKey(), e.getValue());
            }
            mPrefs.edit().putString(KEY_GFX_OVERRIDES, o.toString()).apply();
        } catch (Exception e) {
            AppLog.e("GfxSettings", "Could not save graphics overrides: " + e.getMessage());
        }
    }

    /** Resolves the value actually written to user.ltx for one setting. */
    private String resolveValue(GraphicsOptions.Opt o) {
        String override = mOverrides.get(o.cv);
        if (override != null) return override;
        return o.presetDefault(currentPresetId());
    }

    private void onOverrideChanged() {
        persistOverrides();
        refreshSummary();
    }

    private void refreshSummary() {
        if (mTextSummary == null) return;
        int n = mOverrides.size();
        if (n == 0) {
            mTextSummary.setText("Using the \"" + currentPresetId()
                    + "\" preset defaults. Change any setting to override it.");
        } else {
            mTextSummary.setText(n + " setting" + (n == 1 ? "" : "s")
                    + " overridden on top of \"" + currentPresetId()
                    + "\". Applied on next start.");
        }
    }

    // ------------------------------------------------------------------ panel

    private void buildPanel() {
        mPanel.removeAllViews();
        mRows.clear();
        mLabels.clear();

        for (GraphicsOptions.Group group : GraphicsOptions.build()) {
            TextView header = new TextView(this);
            header.setText(group.title);
            header.setTextColor(getColor(R.color.amber_primary));
            header.setTextSize(11f);
            header.setTypeface(header.getTypeface(), Typeface.BOLD);
            LinearLayout.LayoutParams hp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            hp.topMargin = dp(12);
            hp.bottomMargin = dp(2);
            mPanel.addView(header, hp);

            // Some groups only make sense together (bloom rides on the tonemap
            // pass, gamma runs before both). Say so rather than leaving the user
            // to work out which controls are about the same thing.
            if (group.note != null && !group.note.isEmpty()) {
                TextView note = new TextView(this);
                note.setText(group.note);
                note.setTextColor(getColor(R.color.text_muted));
                note.setTextSize(10f);
                mPanel.addView(note);
            }

            for (GraphicsOptions.Opt o : group.opts) {
                mPanel.addView(buildRow(o));
            }
        }
    }

    /** Builds one row and registers its control under the option's cv. */
    private View buildRow(GraphicsOptions.Opt o) {
        switch (o.kind) {
            case GraphicsOptions.TOGGLE: return buildToggleRow(o);
            case GraphicsOptions.TOKEN: return buildTokenRow(o);
            default: return buildSliderRow(o);
        }
    }

    private View buildToggleRow(GraphicsOptions.Opt o) {
        final CheckBox cb = new CheckBox(this);
        cb.setText(o.label);
        cb.setTextColor(getColor(R.color.text_main));
        cb.setTextSize(12f);
        cb.setOnCheckedChangeListener((b, checked) -> {
            mOverrides.put(o.cv, checked ? "on" : "off");
            onOverrideChanged();
        });
        mRows.put(o.cv, cb);
        return wrapRow(cb);
    }

    private View buildTokenRow(GraphicsOptions.Opt o) {
        final Spinner sp = new Spinner(this);
        ArrayAdapter<String> ad = new ArrayAdapter<>(this,
                android.R.layout.simple_spinner_item, o.tokenLabels);
        ad.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        sp.setAdapter(ad);
        sp.setBackgroundResource(R.drawable.edittext_bg);
        sp.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override public void onItemSelected(AdapterView<?> p, View v, int pos, long id) {
                mOverrides.put(o.cv, o.tokenValues[pos]);
                onOverrideChanged();
            }
            @Override public void onNothingSelected(AdapterView<?> p) {}
        });

        TextView label = new TextView(this);
        label.setText(o.label);
        label.setTextColor(getColor(R.color.text_main));
        label.setTextSize(12f);

        LinearLayout inner = new LinearLayout(this);
        inner.setOrientation(LinearLayout.VERTICAL);
        inner.addView(label);
        LinearLayout.LayoutParams spLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(36));
        spLp.topMargin = dp(2);
        inner.addView(sp, spLp);

        mRows.put(o.cv, sp);
        return wrapRow(inner);
    }

    private View buildSliderRow(GraphicsOptions.Opt o) {
        final TextView label = new TextView(this);
        label.setText(o.label);
        label.setTextColor(getColor(R.color.text_main));
        label.setTextSize(12f);

        final SeekBar seek = new SeekBar(this);
        seek.setMax(o.sliderSteps());

        // A SeekBar reports on every frame of a drag. Updating the label live is
        // fine, but persisting on each of those frames would rewrite prefs dozens
        // of times per second, so the value is stored only when the finger lifts.
        seek.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar sb, int progress, boolean fromUser) {
                label.setText(o.label + ": " + o.format(o.clampToStep(o.min + progress * o.step)));
            }
            @Override public void onStartTrackingTouch(SeekBar sb) {}
            @Override public void onStopTrackingTouch(SeekBar sb) {
                mOverrides.put(o.cv, o.format(o.clampToStep(o.min + sb.getProgress() * o.step)));
                onOverrideChanged();
            }
        });

        LinearLayout inner = new LinearLayout(this);
        inner.setOrientation(LinearLayout.VERTICAL);
        inner.addView(label);
        inner.addView(seek);

        mRows.put(o.cv, seek);
        mLabels.put(o.cv, label);
        return wrapRow(inner);
    }

    /** Consistent gutter so every row lines up down the panel. */
    private View wrapRow(View inner) {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(dp(8), dp(6), dp(8), dp(6));
        box.setBackgroundResource(R.drawable.card_bg);
        box.addView(inner, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT));
        LinearLayout.LayoutParams outer = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        outer.topMargin = dp(6);
        outer.bottomMargin = dp(4);
        box.setLayoutParams(outer);
        return box;
    }

    /**
     * Pushes the resolved value of every setting into its control.
     *
     * <p>Listeners are detached first: setting a spinner or a checkbox fires them
     * just like a tap does, so leaving them attached would turn every preset
     * change into a full set of user overrides -- the panel would then claim the
     * preset's own values were hand-picked and stop following the preset.
     */
    private void syncPanel() {
        for (Map.Entry<String, View> e : mRows.entrySet()) {
            GraphicsOptions.Opt o = GraphicsOptions.find(e.getKey());
            if (o == null) continue;
            String value = resolveValue(o);
            View control = e.getValue();

            if (control instanceof CheckBox) {
                CheckBox cb = (CheckBox) control;
                cb.setOnCheckedChangeListener(null);
                cb.setChecked("on".equals(value));
                cb.setOnCheckedChangeListener((b, checked) -> {
                    mOverrides.put(o.cv, checked ? "on" : "off");
                    onOverrideChanged();
                });
            } else if (control instanceof Spinner) {
                Spinner sp = (Spinner) control;
                List<String> vals = Arrays.asList(o.tokenValues);
                int idx = vals.indexOf(value);
                if (idx < 0) idx = Math.max(0, vals.indexOf(o.presetDefault(currentPresetId())));
                sp.setOnItemSelectedListener(null);
                sp.setSelection(idx);
                sp.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
                    @Override public void onItemSelected(AdapterView<?> p, View v, int pos, long id) {
                        mOverrides.put(o.cv, o.tokenValues[pos]);
                        onOverrideChanged();
                    }
                    @Override public void onNothingSelected(AdapterView<?> p) {}
                });
            } else if (control instanceof SeekBar) {
                SeekBar seek = (SeekBar) control;
                TextView label = mLabels.get(o.cv);
                float parsed;
                try {
                    parsed = Float.parseFloat(value);
                } catch (NumberFormatException ex) {
                    parsed = o.min;
                }
                parsed = o.clampToStep(parsed);
                seek.setOnSeekBarChangeListener(null);
                seek.setProgress(Math.round((parsed - o.min) / o.step));
                if (label != null) {
                    label.setText(o.label + ": " + o.format(parsed));
                }
                seek.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
                    @Override public void onProgressChanged(SeekBar sb, int progress, boolean fromUser) {
                        if (label != null) {
                            label.setText(o.label + ": " + o.format(o.clampToStep(o.min + progress * o.step)));
                        }
                    }
                    @Override public void onStartTrackingTouch(SeekBar sb) {}
                    @Override public void onStopTrackingTouch(SeekBar sb) {
                        mOverrides.put(o.cv, o.format(o.clampToStep(o.min + sb.getProgress() * o.step)));
                        onOverrideChanged();
                    }
                });
            }
        }
        refreshSummary();
    }

    private int dp(int v) {
        return Math.round(v * getResources().getDisplayMetrics().density);
    }
}