package org.monolith;

import android.content.SharedPreferences;
import android.os.Bundle;
import android.view.View;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Spinner;
import android.widget.TextView;

import java.io.File;

/**
 * Подключение выбора профиля игры (Anomaly / GAMMA / Gunslinger /
 * Lost Alpha / оригинальные сборки трилогии) к лаунчеру.
 *
 * <p>Вызывается из {@code LauncherActivity.initViews()}. Профиль задаёт:
 *  * каталог установки (подставляется в поле пути, если найден);
 *  * ключ режима движка (-cop / -cs / -soc) — для сборок с другой
 *    игровой логикой нужен отдельный бинарь движка, это помечается в UI.
 */
final class GameProfileBinder {

    private final LauncherActivity activity;
    private Spinner spinner;
    private TextView info;

    GameProfileBinder(LauncherActivity activity) {
        this.activity = activity;
    }

    void bind() {
        spinner = activity.findViewById(R.id.spinner_game_profile);
        info = activity.findViewById(R.id.text_game_profile_info);
        if (spinner == null) {
            return;
        }

        ArrayAdapter<GameProfile> adapter = new ArrayAdapter<>(activity,
                android.R.layout.simple_spinner_item, GameProfile.ALL);
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        spinner.setAdapter(adapter);

        // восстанавливаем сохранённый выбор
        String saved = prefs().getString("game_profile", "anomaly");
        for (int i = 0; i < GameProfile.ALL.size(); i++) {
            if (GameProfile.ALL.get(i).id.equals(saved)) {
                spinner.setSelection(i);
                break;
            }
        }

        spinner.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> parent, View view, int position, long id) {
                onProfileSelected(position, false);
            }

            @Override
            public void onNothingSelected(AdapterView<?> parent) {
            }
        });

        onProfileSelected(spinner.getSelectedItemPosition(), true);
    }

    /** Текущий выбранный профиль (по умолчанию — Anomaly). */
    GameProfile current() {
        if (spinner == null) {
            return GameProfile.ALL.get(0);
        }
        int pos = spinner.getSelectedItemPosition();
        if (pos < 0 || pos >= GameProfile.ALL.size()) {
            return GameProfile.ALL.get(0);
        }
        return GameProfile.ALL.get(pos);
    }

    private SharedPreferences prefs() {
        return activity.getSharedPreferences(LauncherActivity.PREFS_NAME, LauncherActivity.MODE_PRIVATE);
    }

    private void onProfileSelected(int position, boolean initial) {
        if (position < 0 || position >= GameProfile.ALL.size()) {
            return;
        }
        GameProfile profile = GameProfile.ALL.get(position);
        prefs().edit().putString("game_profile", profile.id).apply();

        if (info != null) {
            StringBuilder sb = new StringBuilder(profile.note);
            File install = profile.findInstall();
            if (install != null) {
                sb.append("\nУстановка: ").append(install.getAbsolutePath());
            } else {
                sb.append("\nУстановка не найдена — укажите путь вручную.");
            }
            if (profile.needsOtherEngine) {
                sb.append("\n⚠ Нужна отдельная сборка движка: игровая логика другой сборки.");
            }
            info.setText(sb.toString());
        }

        // подставляем найденный каталог установки, если пользователь его
        // ещё не задавал вручную
        if (activity.gamePathText().trim().isEmpty() || !initial) {
            File install = profile.findInstall();
            if (install != null) {
                activity.setGamePathText(install.getAbsolutePath());
            }
        }
    }
}
