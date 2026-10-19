package org.monolith;

import android.app.Activity;
import android.content.SharedPreferences;
import android.graphics.Typeface;
import android.os.Bundle;
import android.os.Environment;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import androidx.appcompat.app.AlertDialog;

import java.io.File;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.List;

/**
 * Mod management screen — enables/disables individual mods and patches.
 *
 * Mods live in <game>/mods/ as .db archives or gamedata/ folder trees.
 * Disabling a mod renames .db -> .db.disabled so the engine's LocatorAPI
 * won't pick it up during its directory scan.
 *
 * The "Patches" section works the same way for <game>/patches/.
 *
 * Priority is determined by filename order (alphabetical) — the engine
 * mounts mods in that order, and later archives override earlier ones.
 * Renaming to .disabled removes the mod from the scan entirely.
 */
public class ModManagerActivity extends Activity
{
    private static final String PREFS_NAME = "monolith_launcher_prefs";

    private LinearLayout mModList;
    private LinearLayout mPatchList;
    private Button mBtnBack;
    private Button mBtnAddMod;
    private TextView mTextStatus;

    private File mModsDir;
    private File mPatchesDir;

    @Override
    protected void onCreate(Bundle savedInstanceState)
    {
        super.onCreate(savedInstanceState);

        setContentView(R.layout.activity_mod_manager);

        mModList = findViewById(R.id.mod_list);
        mPatchList = findViewById(R.id.patch_list);
        mBtnBack = findViewById(R.id.btn_mod_back);
        mBtnAddMod = findViewById(R.id.btn_mod_add);
        mTextStatus = findViewById(R.id.mod_status);

        mBtnBack.setOnClickListener(v -> finish());

        mBtnAddMod.setOnClickListener(v -> showAddModDialog());

        // Determine which game mode's mods to show. The launcher stores the
        // game base path and the mode separately; mods/patches live in the
        // per-mode folder that is also passed to the engine.
        SharedPreferences prefs = getSharedPreferences(PREFS_NAME, MODE_PRIVATE);
        String gameMode = prefs.getString("game_mode", "soc");

        String savedPath = prefs.getString("game_path", null);
        File baseDir = (savedPath != null && !savedPath.isEmpty())
            ? new File(savedPath)
            : new File(Environment.getExternalStorageDirectory(), "Monolith");
        File gameDir = new File(baseDir, gameMode);

        mModsDir = new File(gameDir, "mods");
        mPatchesDir = new File(gameDir, "patches");

        if (!mModsDir.exists())
            mModsDir.mkdirs();
        if (!mPatchesDir.exists())
            mPatchesDir.mkdirs();

        refreshModList();
    }

    @Override
    protected void onResume()
    {
        super.onResume();
        refreshModList();
    }

    private void refreshModList()
    {
        mModList.removeAllViews();
        mPatchList.removeAllViews();

        List<ModEntry> mods = scanMods(mModsDir);
        List<ModEntry> patches = scanMods(mPatchesDir);

        if (mods.isEmpty())
        {
            TextView empty = new TextView(this);
            empty.setText("No mods found.\nPlace .db files or gamedata/ folders in:\n" + mModsDir.getAbsolutePath());
            empty.setTextColor(getColor(R.color.text_muted));
            empty.setTextSize(12f);
            empty.setGravity(Gravity.CENTER);
            empty.setPadding(20, 20, 20, 20);
            mModList.addView(empty);
        }
        else
        {
            for (ModEntry mod : mods)
                mModList.addView(buildModRow(mod));
        }

        if (!patches.isEmpty())
        {
            for (ModEntry patch : patches)
                mPatchList.addView(buildModRow(patch));
        }

        mTextStatus.setText("Mods: " + mods.size() + " | Patches: " + patches.size());
    }

    private List<ModEntry> scanMods(File dir)
    {
        List<ModEntry> entries = new ArrayList<>();
        File[] files = dir.listFiles();
        if (files == null)
            return entries;

        for (File f : files)
        {
            String name = f.getName();
            if (name.endsWith(".disabled"))
            {
                entries.add(new ModEntry(f, false, name.substring(0, name.length() - ".disabled".length())));
            }
            else if (name.endsWith(".db") || name.endsWith(".xdb"))
            {
                entries.add(new ModEntry(f, true, name));
            }
            else if (f.isDirectory() && new File(f, "gamedata").isDirectory())
            {
                entries.add(new ModEntry(f, true, name + " (folder)"));
            }
        }

        // Sort by name for consistent priority ordering
        entries.sort((a, b) -> a.displayName.compareTo(b.displayName));

        return entries;
    }

    private View buildModRow(ModEntry mod)
    {
        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setPadding(dp(8), dp(6), dp(8), dp(6));
        row.setBackgroundResource(R.drawable.card_bg);

        // Status indicator
        TextView status = new TextView(this);
        status.setText(mod.enabled ? "●" : "○");
        status.setTextColor(mod.enabled ? getColor(R.color.status_green) : getColor(R.color.text_muted));
        status.setTextSize(16f);
        status.setPadding(dp(8), dp(4), dp(4), dp(4));
        row.addView(status);

        // Name
        TextView name = new TextView(this);
        name.setText(mod.displayName);
        name.setTextColor(getColor(R.color.text_main));
        name.setTextSize(13f);
        name.setTypeface(Typeface.DEFAULT_BOLD);
        LinearLayout.LayoutParams nameLp = new LinearLayout.LayoutParams(
            0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        nameLp.gravity = Gravity.CENTER_VERTICAL;
        row.addView(name, nameLp);

        // Toggle button
        Button toggle = new Button(this);
        toggle.setText(mod.enabled ? "Disable" : "Enable");
        toggle.setTextSize(11f);
        toggle.setBackgroundResource(R.drawable.btn_secondary);
        toggle.setOnClickListener(v -> toggleMod(mod));
        row.addView(toggle);

        // Delete button
        Button delete = new Button(this);
        delete.setText("✕");
        delete.setTextSize(11f);
        delete.setBackgroundResource(R.drawable.btn_secondary);
        delete.setOnClickListener(v -> confirmDelete(mod));
        row.addView(delete);

        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.topMargin = dp(4);
        lp.bottomMargin = dp(4);
        row.setLayoutParams(lp);

        return row;
    }

    private void toggleMod(ModEntry mod)
    {
        File newFile;
        if (mod.enabled)
        {
            // Disable: rename .db -> .db.disabled
            newFile = new File(mod.file.getParentFile(), mod.file.getName() + ".disabled");
        }
        else
        {
            // Enable: rename .db.disabled -> .db
            String newName = mod.file.getName().replace(".disabled", "");
            newFile = new File(mod.file.getParentFile(), newName);
        }

        if (mod.file.renameTo(newFile))
        {
            mod.file = newFile;
            mod.enabled = !mod.enabled;
            Toast.makeText(this, mod.enabled ? "Mod enabled" : "Mod disabled", Toast.LENGTH_SHORT).show();
            refreshModList();
        }
        else
        {
            Toast.makeText(this, "Failed to toggle mod", Toast.LENGTH_SHORT).show();
        }
    }

    private void confirmDelete(ModEntry mod)
    {
        new AlertDialog.Builder(this)
            .setTitle("Delete " + mod.displayName + "?")
            .setMessage("This will permanently remove the mod/patch from disk.")
            .setPositiveButton("Delete", (dialog, which) -> {
                if (mod.file.isDirectory())
                    deleteRecursive(mod.file);
                else
                    mod.file.delete();

                Toast.makeText(this, "Deleted", Toast.LENGTH_SHORT).show();
                refreshModList();
            })
            .setNegativeButton("Cancel", null)
            .show();
    }

    private void deleteRecursive(File f)
    {
        if (f.isDirectory())
        {
            File[] children = f.listFiles();
            if (children != null)
                for (File c : children)
                    deleteRecursive(c);
        }
        f.delete();
    }

    private void showAddModDialog()
    {
        new AlertDialog.Builder(this)
            .setTitle("Add Mod / Patch")
            .setMessage("Place .db files or gamedata/ folders into:\n" +
                mModsDir.getAbsolutePath() +
                "\n\nThen reopen this screen to manage them.")
            .setPositiveButton("Open Folder", (dialog, which) -> {
                // Launch a file manager if available, otherwise just show the path
                Toast.makeText(this, mModsDir.getAbsolutePath(), Toast.LENGTH_LONG).show();
            })
            .setNegativeButton("Close", null)
            .show();
    }

    private static class ModEntry
    {
        File file;
        boolean enabled;
        String displayName;

        ModEntry(File f, boolean e, String n)
        {
            file = f;
            enabled = e;
            displayName = n;
        }
    }

    private int dp(int v)
    {
        return Math.round(v * getResources().getDisplayMetrics().density);
    }
}
