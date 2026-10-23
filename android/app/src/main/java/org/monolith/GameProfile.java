package org.monolith;

import android.os.Environment;

import java.io.File;
import java.util.ArrayList;
import java.util.List;

/**
 * Профили игр, которые умеет запускать лаунчер.
 *
 * <p>В серии X-Ray три оригинальные сборки, и у каждой свой движок:
 *
 * <ul>
 *   <li><b>Тень Чернобыля</b> (SoC, X-Ray 1.0);</li>
 *   <li><b>Чистое небо</b> (CS, X-Ray 1.5) — в openxray поддерживается в
 *       тестовом режиме, работают статический (R1) и OpenGL-рендеры;</li>
 *   <li><b>Зов Припяти</b> (CoP, X-Ray 1.6) — базовая сборка.</li>
 * </ul>
 *
 * <p>Плюс standalone-модификации:
 *
 * <ul>
 *   <li><b>Anomaly</b> 1.5.3 — на движке Monolith (X-Ray 1.6 + правки CoC);</li>
 *   <li><b>GAMMA</b> — модпак поверх Anomaly (mods/gamma/);</li>
 *   <li><b>Gunslinger</b> — совместимый вариант OpenXRay Gunslinger
 *       (переосмысление мода на openxray, база CoP). Оригинальный Gunslinger
 *       с инжектором под наш движок не заработает;</li>
 *   <li><b>Lost Alpha</b> — standalone-мод на базе Тени Чернобыля со своим
 *       исходником движка; запускается движком openxray.</li>
 * </ul>
 *
 * <p>В APK едут два движка:
 * <ul>
 *   <li>{@code libxrEngine.so} — Monolith (Anomaly, GAMMA);</li>
 *   <li>{@code libxrEngine_oxr.so} — openxray (CoP, CS, SoC, Gunslinger,
 *       Lost Alpha).</li>
 * </ul>
 * Лаунчер передаёт движку ключ «-engine <имя>», движок выбирается
 * динамически в libmain.so (src/xr_3da/main.cpp).
 */
final class GameProfile {

    /** Идентификатор профиля (используется в аргументах и в UI). */
    final String id;
    /** Название для интерфейса. */
    final String label;
    /** Имя движка: "monolith" или "oxr". */
    final String engine;
    /** Ключ режима движка: cop / cs / soc (пусто — определяется по умолчанию). */
    final String engineMode;
    /** Имена каталогов установки в /sdcard (в порядке приоритета). */
    final String[] folders;
    /** Короткое пояснение для пользователя. */
    final String note;

    private GameProfile(String id, String label, String engine, String engineMode,
                        String[] folders, String note) {
        this.id = id;
        this.label = label;
        this.engine = engine;
        this.engineMode = engineMode;
        this.folders = folders;
        this.note = note;
    }

    static final List<GameProfile> ALL = new ArrayList<>();

    static {
        // --- Anomaly и модпаки поверх него: движок Monolith ---
        ALL.add(new GameProfile("anomaly", "S.T.A.L.K.E.R. Anomaly 1.5.3", "monolith", "cop",
                new String[]{"OpenXRay/anom", "Anomaly", "S.T.A.L.K.E.R. Anomaly", "STALKER Anomaly"},
                "Standalone-мод на движке Monolith. Базовый профиль."));
        ALL.add(new GameProfile("gamma", "GAMMA (модпак на Anomaly)", "monolith", "cop",
                new String[]{"OpenXRay/anom", "Anomaly", "S.T.A.L.K.E.R. Anomaly"},
                "Модпак на Anomaly. Кладётся в mods/gamma/ рядом с gamedata."));

        // --- Оригинальные сборки трилогии: движок openxray ---
        ALL.add(new GameProfile("cop", "S.T.A.L.K.E.R. Зов Припяти 1.6", "oxr", "cop",
                new String[]{"OpenXRay/cop", "S.T.A.L.K.E.R. Call of Pripyat", "Call of Pripyat", "CoP"},
                "Оригинальный CoP — база X-Ray 1.6."));
        ALL.add(new GameProfile("cs", "S.T.A.L.K.E.R. Чистое небо 1.5", "oxr", "cs",
                new String[]{"OpenXRay/cs", "S.T.A.L.K.E.R. Clear Sky", "Clear Sky", "CS"},
                "Другая игровая логика: движок openxray, режим -cs."));
        ALL.add(new GameProfile("soc", "S.T.A.L.K.EР. Тень Чернобыля 1.0", "oxr", "soc",
                new String[]{"OpenXRay/soc", "S.T.A.L.K.E.R. Shadow of Chernobyl", "Shadow of Chernobyl", "SoC"},
                "Другая игровая логика: движок openxray, режим -soc."));

        // --- Моды, требующие openxray ---
        ALL.add(new GameProfile("gunslinger", "Gunslinger (OpenXRay Gunslinger)", "oxr", "cop",
                new String[]{"OpenXRay/gunslinger", "Gunslinger", "Gunslinger Mod", "S.T.A.L.K.E.R. Gunslinger"},
                "OpenXRay Gunslinger — база CoP. Оригинальный Gunslinger с инжектором не совместим."));
        ALL.add(new GameProfile("lost_alpha", "S.T.A.L.K.EР. Lost Alpha", "oxr", "soc",
                new String[]{"OpenXRay/lost_alpha", "Lost Alpha", "S.T.A.L.K.E.R. Lost Alpha"},
                "Standalone-мод на базе Тени Чернобыля: движок openxray, режим -soc."));
    }

    /** Каталог установки для профиля, если он найден. */
    File findInstall() {
        File root = Environment.getExternalStorageDirectory();
        for (String name : folders) {
            File f = new File(root, name);
            if (f.isDirectory()) {
                return f;
            }
        }
        // Общий корень: /sdcard/OpenXRay/<режим>/ — там, где лежат все
        // сборки (anom, soc, cop, cs).
        File oxr = new File(root, "OpenXRay");
        File[] entries = oxr.listFiles();
        if (entries != null) {
            for (File e : entries) {
                if (!e.isDirectory()) {
                    continue;
                }
                for (String name : folders) {
                    String simple = name.contains("/") ? name.substring(name.indexOf('/') + 1) : name;
                    if (e.getName().equalsIgnoreCase(simple)) {
                        return e;
                    }
                }
            }
        }
        return null;
    }

    /** Аргументы движка для профиля (пустая строка, если ничего не нужно). */
    String engineArgs() {
        StringBuilder sb = new StringBuilder();
        sb.append("-engine ").append(engine).append(' ');
        if (engineMode != null) {
            sb.append('-').append(engineMode).append(' ');
        }
        return sb.toString();
    }

    @Override
    public String toString() {
        return label;
    }
}
