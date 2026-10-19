package org.monolith;

import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.widget.Button;
import android.widget.SeekBar;
import android.widget.Toast;

import androidx.appcompat.app.AlertDialog;
import androidx.appcompat.app.AppCompatActivity;

public class ControlLayoutEditorActivity extends AppCompatActivity {

    private ControlLayoutEditorView mEditorView;
    private Button mBtnReset;
    private Button mBtnCancel;
    private Button mBtnSave;
    private Button mBtnAdd;
    private View mSelectedPanel;
    private View mAddPanel;
    private android.widget.TextView mSelectedTitle;
    private android.widget.TextView mSizeValue;
    private android.widget.SeekBar mSizeSeek;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            android.view.WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = android.view.WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_FULLSCREEN | android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_control_editor);

        hideSystemUI();

        mEditorView = findViewById(R.id.editor_canvas);
        mBtnReset = findViewById(R.id.btn_editor_reset);
        mBtnCancel = findViewById(R.id.btn_editor_cancel);
        mBtnSave = findViewById(R.id.btn_editor_save);
        mBtnAdd = findViewById(R.id.btn_editor_add);
        mSelectedPanel = findViewById(R.id.editor_selected_panel);
        mAddPanel = findViewById(R.id.editor_add_panel);
        mSelectedTitle = findViewById(R.id.editor_selected_title);
        mSizeValue = findViewById(R.id.editor_size_value);
        mSizeSeek = findViewById(R.id.editor_size_seek);

        buildAddPalette();
        wireSelectedPanel();

        // Selection happens on the canvas, so the panel has to follow it.
        mEditorView.setOnSelectedChangeListener(this::onSelectionChanged);

        mBtnReset.setOnClickListener(v -> {
            new AlertDialog.Builder(this)
                .setTitle("Reset to Defaults?")
                .setMessage("All on-screen buttons and joystick will be restored to their original positions.")
                .setPositiveButton("Reset", (dialog, which) -> {
                    mEditorView.resetToDefaults();
                    Toast.makeText(this, "Layout reset to defaults", Toast.LENGTH_SHORT).show();
                })
                .setNegativeButton("Cancel", null)
                .show();
        });

        mBtnCancel.setOnClickListener(v -> finish());

        mBtnSave.setOnClickListener(v -> {
            TouchLayoutConfig.saveLayout(this, mEditorView.getLayoutData());
            Toast.makeText(this, "Control button layout saved!", Toast.LENGTH_SHORT).show();
            finish();
        });
    }

    /**
     * Every action the engine can send, as a tappable chip. Anything already on
     * screen is still listed -- a second copy is allowed, which is how people
     * end up with LMB on both thumbs.
     */
    private void buildAddPalette() {
        final android.widget.LinearLayout list = findViewById(R.id.editor_add_list);
        list.removeAllViews();
        for (final TouchLayoutConfig.ActionDef def : TouchLayoutConfig.catalog()) {
            final Button b = new Button(this);
            b.setText(def.label);
            b.setTextSize(10f);
            b.setAllCaps(false);
            b.setPadding(0, 0, 0, 0);
            b.setBackgroundResource(R.drawable.btn_secondary);
            final android.view.ViewGroup.LayoutParams lp =
                    new android.view.ViewGroup.LayoutParams(
                            android.view.ViewGroup.LayoutParams.MATCH_PARENT,
                            android.view.ViewGroup.LayoutParams.WRAP_CONTENT);
            list.addView(b, lp);
            b.setOnClickListener(v -> {
                mEditorView.beginPlaceAction(def.id);
                mAddPanel.setVisibility(View.GONE);
                Toast.makeText(this, "Tap where to put " + def.label, Toast.LENGTH_SHORT).show();
            });
        }
    }

    private void wireSelectedPanel() {
        // Absolute, and only for touches the user actually made. Feeding the
        // slider's own setProgress() back through the listener would resize the
        // button every time a different one was selected.
        mSizeSeek.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar sb, int progress, boolean fromUser) {
                if (!fromUser) return;
                mEditorView.setSelectedRadius(ControlLayoutEditorView.radiusForProgress(progress));
                mSizeValue.setText(progress + "%");
            }
            @Override public void onStartTrackingTouch(SeekBar sb) {}
            @Override public void onStopTrackingTouch(SeekBar sb) {}
        });

        findViewById(R.id.btn_editor_delete).setOnClickListener(v -> {
            if (!mEditorView.deleteSelected()) {
                Toast.makeText(this, "Nothing selected", Toast.LENGTH_SHORT).show();
            }
            onSelectionChanged(null);
        });

        findViewById(R.id.btn_editor_duplicate).setOnClickListener(v -> {
            if (!mEditorView.duplicateSelected()) {
                Toast.makeText(this, "Nothing selected", Toast.LENGTH_SHORT).show();
            }
        });

        findViewById(R.id.btn_editor_relabel).setOnClickListener(v -> {
            final android.widget.EditText input = new android.widget.EditText(this);
            input.setText(mEditorView.selectedLabel());
            new AlertDialog.Builder(this)
                    .setTitle("Button label")
                    .setMessage("Up to 8 characters, drawn inside the button")
                    .setView(input)
                    .setPositiveButton("OK", (d, w) -> mEditorView.renameSelected(input.getText().toString()))
                    .setNegativeButton("Cancel", null)
                    .show();
        });

        findViewById(R.id.btn_editor_add_done).setOnClickListener(v -> {
            mEditorView.cancelPlaceAction();
            mAddPanel.setVisibility(View.GONE);
        });

        mBtnAdd.setOnClickListener(v -> {
            mSelectedPanel.setVisibility(View.GONE);
            mAddPanel.setVisibility(mAddPanel.getVisibility() == View.VISIBLE ? View.GONE : View.VISIBLE);
        });
    }

    private void onSelectionChanged(String selectedId) {
        if (selectedId == null || "JOYSTICK".equals(selectedId)) {
            mSelectedPanel.setVisibility(View.GONE);
            return;
        }
        mAddPanel.setVisibility(View.GONE);
        mSelectedPanel.setVisibility(View.VISIBLE);
        mSelectedTitle.setText("Selected: " + mEditorView.selectedLabel()
                + "  (" + selectedId + ")");
        final int pct = ControlLayoutEditorView.progressForRadius(mEditorView.selectedRadius());
        mSizeSeek.setProgress(pct);
        mSizeValue.setText(pct + "%");
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            hideSystemUI();
        }
    }

    private void hideSystemUI() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            android.view.Window window = getWindow();
            if (window != null) {
                window.setDecorFitsSystemWindows(false);
                android.view.WindowInsetsController controller = window.getInsetsController();
                if (controller != null) {
                    controller.hide(android.view.WindowInsets.Type.statusBars() | android.view.WindowInsets.Type.navigationBars());
                    controller.setSystemBarsBehavior(android.view.WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                }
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
    }
}
