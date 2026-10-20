package org.monolith;

import android.os.Environment;

import java.io.File;
import java.util.ArrayList;
import java.util.List;

/**
 * Профили игр/сборок, которые умеет запускать лаунчер.
 *
 * <p>Всего в серии X-Ray три оригинальные сборки, и они различаются не
 * только контентом, но и движком:
 *
 * <ul>
 *   <li><b>Тень Чернобыля</b> (SoC, X-Ray 1.0) — движок поддерживается
 *       частично (в openxray — «в подготовке»);</li>
 *   <li><b>Чистое небо</b> (CS, X-Ray 1.5) — поддерживается в тестовом
 *       режиме, работают статический (R1) и OpenGL-рендеры;</li>
 *   <li><b>Зов Припяти</b> (CoP, X-Ray 1.6) — базовая сборка, на её
 *       движке построены все моды ниже.</li>
 * </ul>
 *
 * <p>Порт собран на движке Monolith (xray-monolith) — это X-Ray 1.6 с
 * доработками CoC, то есть база Зова Припяти. Поэтому непосредственно
 * запускаются профили на базе CoP:
 *
 * <ul>
 *   <li><b>Anomaly</b> — отдельная (standalone) модификация 1.5.3;</li>
 *   <li><b>GAMMA</b> — модпак на Anomaly, лежит в {@code mods/gamma/};</li>
 *   <li><b>Gunslinger</b> — есть две версии: оригинальная (инжектор,
 *       собственные риги, только под оригинальный движок — наш порт не
 *       совместим) и {@code OpenXRay Gunslinger} (переосмысление на
 *       openxray, база CoP — совместима, если тот же движок);</li>
 *   <li><b>Lost Alpha</b> — standalone-мод на базе Тени Чернобыля
 *       (1.4002/1.3003) со своим исходником движка; требует сборки
 *       движка под SoC-ветку.</li>
 * </ul>
 *
 * <p>Профили CS/SoC помечены как требующие отдельной сборки движка:
 * игровая логика у них другая, обычный запуск с ключом не переключит
 * игровую часть.
 */
final class GameProfile {

    /** Идентификатор профиля (используется в аргументах и в UI). */
    final String id;
    /** Название для интерфейса. */
    final String label;
    /** Ключ режима движка: cop / cs / soc / null (определяется по умолчанию). */
    final String engineMode;
    /** Имена каталогов установки в /sdcard (в порядке приоритета). */
    final String[] folders;
    /** Требуется отдельная сборка движка (не монолит). */
    final boolean needsOtherEngine;
    /** Короткое пояснение для пользователя. */
    final String note;

    private GameProfile(String id, String label, String engineMode, String[] folders,
                        boolean needsOtherEngine, String note) {
        this.id = id;
        this.label = label;
        this.engineMode = engineMode;
        this.folders = folders;
        this.needsOtherEngine = needsOtherEngine;
        this.note = note;
    }

    static final List<GameProfile> ALL = new ArrayList<>();

    static {
        // --- Сборки на базе Зова Припяти (движок Monolith) ---
        ALL.add(new GameProfile("anomaly", "S.T.A.L.K.E.R. Anomaly 1.5.3", "cop",
                new String[]{"Anomaly", "S.T.A.L.K.E.R. Anomaly", "STALKER Anomaly"},
                false,
                "Standalone-мод на движке Monolith. Базовый профиль."));
        ALL.add(new GameProfile("gamma", "GAMMA (модпак на Anomaly)", "cop",
                new String[]{"Anomaly", "S.T.A.L.K.E.R. Anomaly"},
                false,
                "Модпак на Anomaly. Кладётся в mods/gamma/ рядом с gamedata."));
        ALL.add(new GameProfile("gunslinger", "Gunslinger (OpenXRay Gunslinger)", "cop",
                new String[]{"Gunslinger", "Gunslinger Mod", "S.T.A.L.K.E.R. Gunslinger"},
                false,
                "OpenXRay Gunslinger — база CoP. Оригинальный Gunslinger с инжектором не совместим."));
        ALL.add(new GameProfile("lost_alpha", "S.T.A.L.K.E.R. Lost Alpha", null,
                new String[]{"Lost Alpha", "S.T.A.L.K.E.R. Lost Alpha", "STALKER Lost Alpha"},
                true,
                "Standalone-мод на базе Тени Чернобыля со своим движком — нужна сборка под SoC."));
        // --- Оригинальные сборки трилогии ---
        ALL.add(new GameProfile("cop", "S.T.A.L.K.E.R. Зов Припяти 1.6", "cop",
                new String[]{"S.T.A.L.K.E.R. Call of Pripyat", "Call of Pripyat", "CoP"},
                false,
                "Оригинальный CoP. Работает базовая игровая логика."));
        ALL.add(new GameProfile("cs", "S.T.A.L.K.E.R. Чистое небо 1.5", "cs",
                new String[]{"S.T.A.L.K.E.R. Clear Sky", "Clear Sky", "CS"},
                true,
                "Другая игровая логика: нужна сборка движка с поддержкой CS."));
        ALL.add(new GameProfile("soc", "S.T.A.L.K.E.R. Тень Чернобыля 1.0", "soc",
                new String[]{"S.T.A.L.K.E.R. Shadow of Chernobyl", "Shadow of Chernobyl", "SoC"},
                true,
                "Другая игровая логика: нужна сборка движка с поддержкой SoC."));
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
        return null;
    }

    /** Аргументы движка для профиля (пустая строка, если ничего не нужно). */
    String engineArgs() {
        if (engineMode == null) {
            return "";
        }
        if ("cop".equals(engineMode)) {
            return "-cop ";
        }
        if ("cs".equals(engineMode)) {
            return "-cs ";
        }
        return "-soc ";
    }

    @Override
    public String toString() {
        return label;
    }
}
