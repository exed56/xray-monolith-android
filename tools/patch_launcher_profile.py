import re

p = 'android/app/src/main/java/org/monolith/LauncherActivity.java'
s = open(p, encoding='utf-8').read()

# 1) PREFS_NAME — package-private (используется GameProfileSupport)
s = s.replace('    private static final String PREFS_NAME = "monolith_launcher_prefs";',
              '    static final String PREFS_NAME = "monolith_launcher_prefs";')

# 2) поля профиля и методы доступа
if 'mGameProfileBinder' not in s:
    anchor = '    private SharedPreferences mPrefs;'
    s = s.replace(anchor, anchor + '\n    private GameProfileBinder mGameProfileBinder;', 1)

# 3) инициализация в initViews()
if 'mGameProfileBinder = new GameProfileBinder' not in s:
    anchor2 = '        mEditGamePath = findViewById(R.id.edit_game_path);'
    s = s.replace(anchor2,
                  '        mGameProfileBinder = new GameProfileBinder(this);\n'
                  '        mGameProfileBinder.bind();\n' + anchor2, 1)

# 4) методы доступа к пути
if 'String gamePathText()' not in s:
    methods = '''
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
'''
    # вставляем перед последним закрывающим классом
    idx = s.rfind('}')
    s = s[:idx] + methods + s[idx:]

# 5) добавляем ключ режима движка в аргументы запуска
if 'profileEngineArgs()' not in s.split('// Build args string')[-1][:2000]:
    anchor3 = '        argsBuilder.append("-rgl ");'
    s = s.replace(anchor3,
                  '        argsBuilder.append("-rgl ");\n'
                  '        // Ключ режима движка (-cop / -cs / -soc) из выбранного профиля.\n'
                  '        String profileArgs = profileEngineArgs();\n'
                  '        if (!profileArgs.isEmpty()) {\n'
                  '            argsBuilder.append(profileArgs);\n'
                  '        }', 1)

open(p, 'w', encoding='utf-8').write(s)
print('LauncherActivity.java: профиль игры подключён')
