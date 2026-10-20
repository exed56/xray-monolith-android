# Android-порт X-Ray Monolith (Anomaly 1.5.3) — состояние

Дата: 20 октября 2026. Репозиторий: `lesad710/xray-monolith-android`.

## Коротко

Движок переведён на Android (arm64-v8a, NDK 27, API 24) на базе
готового GLES-порта из `openxray-android`. Собранное ядро, скриптовый
движок, физика и конвертер текстур. Слой рендера заменён на GL-версию
openxray; Anomaly-специфика рендера (9 блендеров, 10 фаз пост-обработки)
требует переноса на GL — это задача коллеги.

Упаковка APK работает: `build_apk.sh` собирает подписанный APK.

## Что собрано и проверено

| модуль | состояние | артефакт |
|---|---|---|
| `xrCore` | ✅ собран | `libxrCore.so` (7.6 МБ) |
| `xrLuabind` | ✅ собран | `libxrLuabind.so` |
| `xrLuaJIT` | ✅ собран | `libxrLuaJIT.so` |
| `xrODE` (физика) | ✅ собран | `libxrODE.so` |
| `texprep` | ✅ собран | `libtexprep.so` (конвертер текстур DXT→ASTC) |
| APK | ✅ собирается | `android/app/build/outputs/apk/release/app-release.apk` |
| `xrEngine` (весь движок) | ⏳ не линкуется | 894 .o, ~1940 файлов с ошибками |
| `xrGame` | ⏳ частично | ~190 .o собрано |
| слой рендера (GL) | ⏳ | 15 .o, 217 файлов с ошибками |

Команды:

```bash
./build_android.sh            # нативная часть (по умолчанию — xrCore)
./build_android.sh xrEngine   # конкретный таргет
./build_apk.sh                # нативная часть + APK
./tools/errs.sh               # текущие ошибки, сгруппированные
```

## Как устроен порт

### Слой рендера — из openxray-android

Это главное решение, и оно перечеркнуло прежний подход «чинить D3D-слой
monolith». В openxray-android уже есть работающая реализация GLES 3.2 на
SDL2, и она перенесена целиком:

* `src/Layers/xrRender` — 104 файла общего слоя (DS-graph, сектора, шейдеры);
* `src/Layers/xrRenderGL` — 22 GL-замены D3D-файлов;
* `src/Layers/xrRenderPC_GL` — 13 файлов точки входа GL-рендера;
* `src/Layers/xrRender_R2` — 35 файлов R2-рендерера;
* `src/Include/xrRender` — публичный API рендера.

Anomaly-специфика рендера (в отличие от openxray) осталась в D3D-виде и
требует переноса на GL — см. `docs/TASK_RENDERER.md`.

### xrCDB и xrParticles — тоже из openxray

Слой рендера openxray рассчитан на API xrCDB openxray (`SpatialData` с
номером сектора вместо указателя, `SpatialBase`, `xrXRC` с именем,
`xr_fixed_map`). Поэтому `src/xrCDB` и `src/xrParticles` заменены на
версии openxray. Старый OPC-код (22 файла) удалён.

Мост между API: в `src/xrCDB/ISpatial.h` добавлены `GetSpatialData()`,
`sector_id`, `SpatialBase`, `spatial_updatesector()`; старый API монолита
продолжает работать.

### Интерфейс рендера сведён в один

`monolith IRender_interface` (63 метода) + `openxray IRender` (76) →
единый `IRender` (104 метода) в `src/xrEngine/Render.h`. 28 методов,
которых нет в GL-реализации openxray, сделаны заглушками.

### Глобалы — через GEnv

`Render`, `DU`, `UIRender`, `DRender`, `RenderFactory` живут в
`EngineGlobalEnvironment` (как в openxray). Код переведён механически
(`tools/migrate_to_genv.py`).

### Сборка — одним таргетом

Модули X-Ray образуют циклы зависимостей (`xrEngine ↔ xrGame`,
`xrPhysics ↔ xrServerEntities`); в ELF с `--no-undefined` цикл не
линкуется. Все модули собраны в одну `libxrEngine.so`; `libxrCore.so`
осталась отдельной (базовый модуль, циклов нет).

### Слой совместимости Win32 → POSIX

`src/Common/PlatformLinux.inl` — CRT-шимы MSVC (`_alloca`, `_strlwr`,
`_splitpath_s`, `_i64toa_s` с порядком аргументов value-first, `_msize`,
`_expand`, `_tzset`, `_strdate`/`_strtime`, `__int64`), `QueryPerformanceCounter`
через `CLOCK_MONOTONIC`, типы Win32, `__fastcall`/`_stdcall`/`interface`.

`src/Common/compat/` — заглушки `windows.h`, `dinput.h`, `ddraw.h`, `vfw.h`,
`shellapi.h`, `process.h`, `mmsystem.h`, `cfgmgr32.h`, `initguid.h`, `dxerr.h`,
`intrin.h`, `tbb/*` (на `std::thread`), `sse2neon`.

`src/Common/d3d9compat.hpp` (штатная заглушка монолита) + сгенерированная
`src/Common/compat/d3d9.h` (константы D3D9, генератор
`tools/gen_d3d_compat.py`).

## Инструменты

| файл | что делает |
|---|---|
| `tools/errs.sh` | текущие ошибки, сгруппированные по причинам |
| `tools/add_missing_includes_auto.py` | доставляет include по сообщениям компилятора |
| `tools/fix_typename.py` | добавляет/убирает `typename` по ошибкам clang |
| `tools/gen_d3d_compat.py` | генерирует заглушку D3D9 (1432 константы) |
| `tools/gen_gl_render_cmake.py` | генерирует CMake-списки слоя рендера |
| `tools/merge_render_interface.py` | слияние интерфейсов рендера |
| `tools/migrate_to_genv.py` | перевод глобалов на `GEnv` |
| `tools/fix_batch_*.py` | точечные правки по конкретным ошибкам |
| `tools/compile_header.sh` | быстрая проверка одного заголовка (быстрее полной сборки) |
| `tools/fix_msvc_leniency.py` | типовые расхождения MSVC → clang |
| `tools/resolve_merge_conflicts.py` | разрешение конфликтов трёхстороннего слияния |

## Что осталось (по убыванию влияния)

### 1. Anomaly-специфика рендера на GL — 217 файлов (задача коллеги)

Файлы `src/Layers/xrRender/blenders/Blender_Lm(EbB).cpp`,
`Blender_Model_EbB.cpp`, `Blender_detail_still.cpp`, `Blender_Blur.cpp`,
`Blender_tree.cpp` и 10 фаз `rendertarget_phase_*.cpp` написаны под D3D9.
Нужны GL-версии. Подробности и приоритеты — в `docs/TASK_RENDERER.md`.

### 2. Код ИИ и навигации — ~700 файлов (xrGame/ai)

Старый код X-Ray 1.6 написан с допущениями MSVC: `typedef X X;` (перекрытие
параметра шаблона), обращения к членам зависимого базового класса,
независимые циклы инстанцирования. Часть исправлена (граф, селекторы
локаций), осталось ~490 файлов.

**Рекомендация:** перенести `src/xrAICore` из openxray (там ИИ-модуль
переписан) и адаптировать Anomaly-правки поверх — это дешевле, чем
чинить поштучно.

### 3. UI игры — 119 файлов (xrGame/ui)

Тот же класс проблем: старые шаблоны, `IUnknown`, конфликты типов с
openxray-API.

### 4. Прочее

* `xrNetServer` (38 файлов) — сетевой код, для одиночной игры не нужен;
  можно исключить из сборки.
* `xrEngine` — собирается на 56 .o, блокируется слоем рендера.

## Известные подводные камни

* **Регистр имён.** Windows не различает регистр, Linux — различает.
  В дереве десятки `#include "xrmessages.h"` при файле `xrMessages.h`.
  Скрипт `tools/fix_include_case.py` приводит регистр к фактическому.
* **Циклы инстанцирования шаблонов.** Главная ловушка. `CVertex` требует
  `CGraphAbstract::CEdge`, а `CEdge` — `CVertex`; MSVC разрывал цикл
  лениво, clang — нет. Решается передачей типа по параметру шаблона.
* **Имена из зависимого базового класса** при разборе шаблона не ищутся —
  нужен `using inherited::member;`.
* **`typedef X X;`** — запрещено стандартом ([temp.local]/6).
* **Предварительное объявление `enum X;`** без базового типа — запрещено.
* **Неявные преобразования указателей** на базовый класс — MSVC прощал.
* **Члены зависимого базового класса** при разборе шаблона не ищутся —
  нужен `this->member`.
* **Комментарий `//` внутри многострочного `#define`** съедает продолжение
  строки и весь макрос. Такие комментарии — только над `#define`.
* **`template` перед вложенным классом-шаблоном** в out-of-line определении
  (`...::template CDataStorage<...>::~CDataStorage()`).
* **Дублирующиеся заголовки.** `src/Common/object_*.h` и
  `src/xrServerEntities/object_*.h` — две копии; оставлена одна.
  `src/xrCommon/*.h` — прокси на `src/xrCore/_stl_extensions.h`.
* **Генератор D3D-заглушки** не должен определять имена классов как макросы
  (`D3DXRenderBase` превращался в число — из-за этого ломался весь слой
  рендера). Учтено.
* **`interface`** — ключевое слово MSVC, в коде движка используется как
  объявление чистого интерфейса.

## Данные игры

См. `docs/ANDROID_ASSETS.md`: игра кладётся в `/sdcard/Anomaly/`
(`gamedata/`, `db0`…`db5`, `mods/`, `patches/`).

## Требования к окружению

* NDK 27.0.12077973, CMake 3.22+, Ninja, JDK 17, Android SDK
  (build-tools 34+, platform 34).
* Сеть для первой загрузки зависимостей (ogg, vorbis, lzo, openal-soft,
  SDL2) — дальше используется кэш `../oxr_deps`.
* `sudo` не требуется.
