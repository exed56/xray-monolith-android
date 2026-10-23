# Как запустить игру на Android-порте

Коротко: лаунчер сам находит установки в общем корне
`/sdcard/OpenXRay/<режим>/` и запускает нужный движок.

## 1. Куда класть файлы

Все сборки кладутся рядом, в подпапки по режиму:

```
/sdcard/OpenXRay/
├── anom/     ← S.T.A.L.K.E.R. Anomaly 1.5.3
├── soc/      ← S.T.A.L.K.E.R. Тень Чернобыля
├── cop/      ← S.T.A.L.K.E.R. Зов Припяти
├── cs/       ← S.T.A.L.K.E.R. Чистое небо
├── gunslinger/    ← OpenXRay Gunslinger (если есть)
└── lost_alpha/   ← S.T.A.L.K.E.R. Lost Alpha (если есть)
```

Внутри каждой папки — распакованная дистрибуция игры:

```
anom/
├── db0 … db5     ← архивы X-Ray (db0 … db5)
├── gamedata/     ← скрипты, конфиги, текстуры, звуки, уровни
├── mods/         ← можно пустой, сюда ложится GAMMA
├── patches/      ← можно пустой
└── fsgame.ltx    ← главный конфиг
```

Требования к структуре:

* `gamedata/` — **обязательно**. Без него движок не стартует: не найдёт
  `system/`, `scripts/`, `configs/`, `textures/`, `sounds/`, `levels/`.
* `db0`…`db5` — файлы-архивы X-Ray (не `.db` расширение, а «паки» с
  индексами). Если дистрибуция пришла в виде `.db` — это уже распакованные
  архивы, просто положите как есть.
* `mods/` и `patches/` — лаунчер создаёт их сам, если их нет, но лучше
  создать заранее.

Путь можно задать и вручную: в лаунчере есть поле «GAME ASSETS PATH» и
кнопка обзора ✓. Старые раскладки (`/sdcard/Anomaly` и т. п.) тоже
поддерживаются — лаунчер ищет их как запасной вариант ✓.

## 2. Как запустить

```bash
# на компьютере, где распакован Anomaly
cd /путь/к/Anomaly
adb push db0 db1 db2 db3 db4 db5 gamedata mods patches fsgame.ltx /sdcard/OpenXRay/anom/

adb shell mkdir -p /sdcard/OpenXRay/anom
```

Либо импорт zip прямо в приложении: в лаунчере есть «импорт архива»
(`ZipImporter`) ✓.

В лаунчере выбирается **профиль игры** (GAME PROFILE):

| Профиль | Каталог | Движок |
|---|---|---|
| S.T.A.L.K.E.R. Anomaly 1.5.3 | `OpenXRay/anom` | Monolith (`libxrEngine.so`) |
| GAMMA (модпак) | `OpenXRay/anom` + `mods/gamma/` | Monolith |
| S.T.A.L.K.E.R. Зов Припяти | `OpenXRay/cop` | openxray (`libxrEngine_oxr.so`) |
| S.T.A.L.K.E.R. Чистое небо | `OpenXRay/cs` | openxray, режим `-cs` |
| S.T.A.L.K.EР. Тень Чернобыля | `OpenXRay/soc` | openxray, режим `-soc` |
| Gunslinger (OpenXRay Gunslinger) | `OpenXRay/gunslinger` | openxray |
| S.T.A.L.K.EР. Lost Alpha | `OpenXRay/lost_alpha` | openxray, режим `-soc` |

Движок выбирается динамически: лаунчер передаёт ключ `-engine
monolith|oxr`, а `libmain.so` (`src/xr_3da/main.cpp`) подгружает нужную
библиотеку через `dlopen` ✓.

### Про оригинальный Gunslinger

Оригинальный Gunslinger Mod использует инжектор, патчащий оригинальный
бинарь движка, и собственные риги скелета — с модифицированным движком он
не заработает. Совместимый вариант — **OpenXRay Gunslinger** (переосмысление
мода на движке openxray, база CoP) ✓.

### Про Lost Alpha

Standalone-мод на базе Тени Чернобыля (1.4002/1.3003) со своим исходником
движка. Запускается движком openxray в режиме `-soc`; полная совместимость
не гарантирована ✓.

## 3. Моды (GAMMA и другие)

Мод — это папка в `mods/` внутри каталога игры:

```
/sdcard/OpenXRay/anom/mods/gamma/gamedata/...
```

Движок подхватывает их сам (см. `$arch_dir_mods$` в `fsgame.ltx`) ✓.
Лаунчер показывает список найденных модов ✓.

## 4. Текстуры

Движок на Android не умеет DXT. Перед первым запуском лаунчер запускает
`libtexprep.so` — она конвертирует текстуры из `.db`-архивов в ASTC/ETC2
прямо на телефоне ✓. Это происходит автоматически при старте игры ✓
(долго, ~10–30 минут, в зависимости от объёма).

Если хотите заранее: `tools/convert_gamedata.py` (в репозитории openxray-android)
распаковывает `.db` и кладёт готовые текстуры в `res/<режим>/gamedata/textures/`
✓.

## 5. Логи

* `logcat -s Monolith:*` — лог движка ✓
* `/sdcard/OpenXRay/anom/memory.log` — лог движка в файле ✓
* В лаунчере кнопка «просмотр логов» ✓
