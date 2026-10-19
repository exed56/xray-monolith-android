# Android-порт X-Ray Monolith (Anomaly)

## Статус: в разработке

Порт движка X-Ray Monolith (X-Ray 1.6, Modded Exes Edition) под Android
(`arm64-v8a`, OpenGL ES 3.x через SDL2). Цель — чтобы в Anomaly (и в
модпаке GAMMA) можно было играть с телефона.

Репозиторий самостоятельный, история не связана с форком
`themrdemonized/xray-monolith`.

---

## Отличия от openxray-android

| | openxray-android (X-Ray 16) | xray-monolith-android (X-Ray 1.6) |
|---|---|---|
| Сборка | CMake + Gradle + NDK | CMake + Gradle + NDK (то же) |
| Рендер | `xrRenderGL` (OpenGL ES) + DX | `xrRender` (общий) + `xrRenderGL` (GLES) — **в работе** |
| Окно/ввод | SDL2 | SDL2 |
| Платформа | `src/Common/Platform.hpp` (мультиплатформа) | `src/Common/Platform.hpp` + `src/Common/compat/` |
| Скрипты | LuaJIT 2.1 + luabind (апстрим) | **LuaJIT 2.1** (не 2.0.4!) + **luabind-форк ForserX** |
| Игра | SoC/CS/CoP по отдельности | Anomaly 1.5.3 (один набор данных) |
| Побочное | — | Discord RPC, ReShade, NVTT, DXERR, StackWalker, ICU, CxImage → **исключены** |
| Циклы зависимостей | нет (openxray их разорвал) | **есть** → весь движок слит в один `.so` |

---

## Что уже сделано

### Фундамент
- [x] Отдельный репозиторий без общей истории с форком.
- [x] `docs/ANDROID_PORT.md` — этот план.
- [x] `android/` — Gradle-проект (лаунчер, touch-оверлей, texprep, ZIP-импорт, менеджер модов).
- [x] POSIX-слой: `src/Common/Platform.hpp` + `PlatformLinux.inl` + `src/Common/compat/`.
- [x] CMake-сборка под NDK 27 / arm64-v8a: `./build_android.sh`.

### Слой совместимости (`src/Common/compat/`)
- [x] `windows.h`, `windowsx.h` — тянут `xrCore_platform.h`, поднимающий типы Win32.
- [x] `d3d9types.h` — заглушка ради пары типов.
- [x] `xmmintrin.h` / `emmintrin.h` / `mmintrin.h` / `pmmintrin.h` / `tmmintrin.h` /
      `smmintrin.h` / `immintrin.h` — sse2neon (OPCODE целиком на `_mm_*`).
- [x] `tbb/{blocked_range,parallel_for,parallel_for_each}.h` — своя реализация на
      `std::thread` (Intel oneTBB в дереве есть только заголовками).

### Платформенный слой (`src/Common/PlatformLinux.inl`)
- [x] CRT-шимы MSVC: `_alloca`, `_strlwr`, `_splitpath_s`, `_strtoui64`,
      `_i64toa_s`/`_ui64toa_s` (порядок аргументов value-first, как в вызовах
      monolith), `_msize`, `_expand`, `_tzset`, `_strdate`/`_strtime`, `__int64`.
- [x] `QueryPerformanceCounter`/`Frequency` через `CLOCK_MONOTONIC`,
      `timeBeginPeriod`, `GetCurrentThreadId`.
- [x] Типы Win32, которых нет в Bionic: `VOID`, `PVOID`, `BOOLEAN`, `HDC`, `HWND`,
      `HMONITOR`, `UINT8/16/32`, `WAVEFORMATEX`, `WAVE_FORMAT_*`.
- [x] Ключевые слова MSVC: `__w64`, `__forceinline`, `__assume`, `__pragma`, `__int8`.
- [x] `using std::type_info` — luabind использует `type_info` без `std::`.
- [x] `ENGINE_API` / `DLL_API` / `ECORE_API` — объявлены глобально.

### Сборка
- [x] `xrCore` собирается под arm64 → `libxrCore.so` (7.3 МБ).
- [x] GLOB-ы переписаны с `CONFIGURE_DEPENDS` — старые `file(GLOB "*.cpp")` молча
      теряли **342 файла** (`xrGame/ui`, `ai/monsters`, `ik/`, `xrPhysics/tri-colliderknoopc`).
- [x] Весь движок слит в `libxrEngine.so` (см. «Важные решения»).
- [x] `luabind` — форк из `src/3rd party` (ForserX), не openxray-версия.
- [x] `LuaJIT` — `Externals/LuaJIT` (v2.1, есть ARM64), не вендоренный 2.0.4.
- [x] `Externals/OPCODE` отключён — дублирует вендоренную копию в `src/xrCDB`.
- [x] LZO: `lzo-2.10` не экспортирует include-каталоги из target — пробрасываем вручную.
- [x] Глобалы `Render`/`DU`/`UIRender`/`DRender` перенесены в `xrCore`, чтобы
      разорвать цикл `xrRender → xrCDB → xrRender`.

### Адаптация исходников
- [x] Регистр в include-путях: ~2900 директив (`ispatial.h` → `ISpatial.h`,
      `xrcore/…` → `xrCore/…`, `isheduled.h` → `ISheduled.h`, …).
- [x] Обратные слэши в путях → прямые (158 мест).
- [x] `#pragma comment(lib,…)` — на ELF попадает в `.drectve`, `ld.lld` ищет `*.lib`.
- [x] `__declspec(thread)` → `thread_local`; MMX-ассемблер `xrMemory_pso_*` — только x86.
- [x] SEH (`__try/__except`) — под `#if XR_PLATFORM_WINDOWS`.
- [x] Чисто виртуальные деструкторы получили определения; тело у `= 0 { }` убрано.
- [x] Суффиксы литералов MSVC: `1ui64` → `1ULL`, `0x80000000ui32` → `…U`.
- [x] Токен-пастинг `spoint##[0]` → `spoint[0]`.
- [x] `enum EHitType` получил фиксированный базовый тип.
- [x] `xrDebug`: монолитовский API реализован поверх openxray-API
      (`xrDebug_monolith.cpp`) — сохраняются и проверки `VERIFY`, и
      Android-поведение диалогов.
- [x] Память: `mem_usage`/`vminfo` через `/proc/self/statm` вместо `_heapwalk`.
- [x] `thread_spawn` через `pthread` с detached-атрибутом.
- [x] `cpuid.cpp`: POSIX-реализация через `sysconf`/`getauxval`.
- [x] ODE: `Externals/ode/include` сделан `PUBLIC`.
- [x] DirectSound (`NotificationClient`), WASAPI, ACM — выключены.

---

## Что осталось

### Фаза B. Слинковка и ядро
- [ ] `libxrEngine.so` — слинковать (сейчас компилируется, не собирается в `.so`).
- [ ] Разобрать оставшиеся межмодульные символы (`CConsole::Execute`,
      `g_actor_allow_ladder`, `SPHNetState::net_Export`, `typeinfo for CObject`).
- [ ] Точка входа: `main()` → `SDL_main` (замена `WinMain` в `x_ray.cpp`).
- [ ] SDL2-цикл вместо WinAPI-цикла `Device_wndproc`.

### Фаза C. Рендер GLES
- [ ] Связать `Layers/xrRenderGL` из openxray-android с монолитовскими
      `xrRender`/`xrRender_R2`.
- [ ] GL-реализации для монолитовских блендеров, которых нет в openxray:
      `blender_dof`, `blender_lut`, `blender_nightvision`, `blender_pp_bloom`,
      `blender_smaa`, `blender_sunshafts`, `blender_gasmask_dudv`,
      `blender_gasmask_drops`, `rendertarget_phase_{dof,lut,nightvision,pp_bloom,smaa,sunshafts,blur}`.
- [ ] `Blender_Lm(EbB)` вместо `Blender_LaEmB`.
- [ ] Хуки стриминга `BeginFrame`/`EndFrame` в `CRender::Render`.
- [ ] Оптимизации под мобильные GPU.

### Фаза D. Игровой слой
- [ ] `xrGame` под LuaJIT 2.1 (форк monolith) — замена `#ifdef` на Windows.
- [ ] UI-скрипты диалогов Load/Save/Options.
- [ ] Бюджеты планировщика/скриптов/физики под мобильные CPU.

### Фаза E. Память и APK
- [ ] `TextureStreamer` (бюджет GPU + LRU) — перенос из openxray-android.
- [ ] Стриминг секторов (`CSector`, `build_subspace`).
- [ ] `libtexprep.so` — конвертация текстур в ASTC на устройстве.
- [ ] Сборка APK, установка, запуск игры.

---

## Важные решения

**Весь движок — одна библиотека.** Модули X-Ray образуют циклические
зависимости (`xrEngine` ↔ `xrGame`, `xrPhysics` ↔ `xrServerEntities`,
`xrSound` → `xrEngine`). На Windows это работало за счёт импортов между DLL;
в ELF с `-Wl,--no-undefined` — нет: линкер требует определения каждого
символа, а CMake отказывается строить цикл между shared-библиотеками.
Поэтому на Android всё слито в `libxrEngine.so`, а `libxrCore.so` остаётся
отдельной базовой библиотекой (циклических ссылок у него нет).

**CRC32C нельзя подменять.** `crc32.cpp` считает CRC32C (полином Кастаньоли)
через ARM ACLE (`-march=armv8-a+crc`), а не табличным fallback с полиномом
IEEE. Полином участвует в валидации `.db`-архивов и сейвов — подмена
сломала бы совместимость с уже существующими сохранениями.

**LuaJIT 2.1, а не 2.0.4.** Вендоренный в monolith LuaJIT 2.0.4 не имеет
бэкенда ARM64 вовсе (`lj_arch.h`: x86, x64, arm, ppc, mips) — на телефоне он
работал бы только интерпретатором. Взят форк OpenXRay (ветка `v2.1`).

**luabind — форк monolith.** `src/3rd party/luabind` (ForserX/luabind-latest)
добавляет `luabind::functor` и другое API, на котором написан весь скриптовый
слой. OpenXRay-версия из `Externals/luabind` не подходит.

---

## Сборка

```bash
git submodule update --init --recursive
./build_android.sh xrCore    # один модуль
./build_android.sh           # всё
```

Требуется NDK 27.0.12077973 в `$ANDROID_SDK_ROOT/ndk/`.

---

## Ссылки

- X-Ray Monolith: <https://github.com/themrdemonized/xray-monolith>
- OpenXRay Android (предыдущий опыт): <https://github.com/lesad710/openxray-android>
- Документация по моддингу Anomaly: <https://anomaly-modding-book.netlify.app>
