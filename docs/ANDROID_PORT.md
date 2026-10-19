# Android-порт X-Ray Monolith (Anomaly)

## Статус: В разработке

Этот документ описывает порт движка `xray-monolith` (X-Ray 1.6 «Monolith», движок STALKER Anomaly 1.5.3) на Android (`arm64-v8a`, OpenGL ES 3.x через SDL2).

Порт опирается на уже существующий Android-порт `openxray-android` (X-Ray 16 / OpenXRay): оттуда переиспользуется Java-обвязка (лаунчер, touch overlay, `texprep`, ZIP-импорт, менеджер модов) и проверенные движковые решения (стриминг текстур, куллинг секторов, определение форматов ASTC/ETC2, SDL-цикл, краш-хендлеры).

---

## Отличия от openxray-android

| | openxray-android (X-Ray 16) | xray-monolith (X-Ray 1.6) |
|---|---|---|
| Сборка | CMake + Gradle + NDK | MSVC `engine.sln` + `.vcxproj` (Windows-only) → **CMake + Android NDK** |
| Рендер | `xrRenderGL` (OpenGL ES) + DX | только D3D9/10/11 (`xrRenderPC_R1..R4`) → **OpenGL ES через xrRenderGL** |
| Окно/ввод | SDL2 | WinAPI (`Device_wndproc.cpp`), меню/хуки Windows → **SDL2** |
| Платформа | `src/Common/Platform.hpp` (мультиплатформа) | `xrCore/xrCore_platform.h` включает `<windows.h>` напрямую → **POSIX/Android compat layer** |
| Скрипты | LuaJIT + luabind (апстрим) | LuaJIT-2 + luabind + lua-extensions (форк) |
| Игра | SoC/CS/CoP по отдельности | Anomaly (CoP-движок, один набор данных) |
| Побочное | — | Discord RPC, ReShade, NVTT, DXERR, StackWalker, TBB, ICU, CxImage → **исключены** |

Цель: **один APK, запускающий движок monolith с данными Anomaly на телефоне.**

---

## Фазы работ

### Фаза A. Фундамент сборки и платформы (текущая)
- [x] Ветка `android` в локальном форке.
- [x] `docs/ANDROID_PORT.md` — этот план.
- [x] `android/` — Gradle-проект (лаунчер, touch, texprep, ZIP, моды), адаптированный под одну игру (Anomaly).
- [x] Платформенный слой POSIX/Android:
  - `src/xrCore/Platform.hpp` — кроссплатформенные макросы `XR_PLATFORM_ANDROID` и т.п.
  - `src/xrCore/xrCore_platform_posix.h` — типы и shims WinAPI (LPCSTR/DWORD/HANDLE/HWND, `Sleep`, `_findfirst`, `_splitpath`, `strcpy_s` и т.п.).
  - Модифицированы: `_stl_extensions.h`, `_types.h`, `xrCore.h`, `xrCore_platform.h`.
- [x] CMake-сборка для Android NDK:
  - Корневой `CMakeLists.txt`, `cmake/XRay.*.cmake`, Android-тулчейн.
  - Сборка исходников через `file(GLOB)` для автоматического включения всех файлов.
- [ ] Точка входа: `main()` → `SDL_main` (замена `WinMain` в `x_ray.cpp`), SDL2-цикл вместо WinAPI-цикла `Device_wndproc`.

### Фаза B. Ядро движка (xrCore/xrEngine) под Android
- [ ] Файловая система: `LocatorAPI` без `io.h`/`mmap`-специфики Windows, поиск корня игры через `-game_path`.
- [ ] Логи/краши: logcat-вывод, `log`-файл в `_appdata_/logs`, краш-хендлер с `sigaltstack` и `_Unwind_Backtrace`.
- [ ] Память: свои аллокаторы monolith (`xrMemory_pso*`, `VirtualAlloc`) → POSIX (`mmap`/`malloc`).
- [ ] Потоки: `_beginthreadex`/`CreateThread` → `std::thread`/`pthread`.
- [ ] Окно и ввод: SDL2 window + события клавиатуры/мыши; тач — Java-оверлей синтезирует клавиши/мышь для движка.
- [ ] Звук: OpenAL-soft, контекст stereo 48 кГц.

### Фаза C. Рендер GLES
- [ ] Перенести `Layers/xrRenderGL` (GL-бэкенд) из openxray-android.
- [ ] Связать с monolith-овскими `xrRender`/`xrRender_R2` (шейдеры, блендеры, `R_dsgraph`).
- [ ] Определение форматов текстур ASTC/ETC2/KTX (`glTexture.cpp`), GPU-генерация mip.
- [ ] `xrCamera`/`CRender::Render` хуки стриминга (`BeginFrame`/`EndFrame`).
- [ ] Оптимизации под мобильные GPU (слабый-GPU эвристика, отключение advanced post-process по умолчанию).

### Фаза D. Игровой слой
- [ ] `xrGame` под LuaJIT-2 (monolith-форк), аккуратно с `#ifdef` на Windows.
- [ ] UI-скрипты диалогов Load/Save/Options.
- [ ] Бюджеты планировщика/скриптов/физики под мобильные CPU.
- [ ] Touch-мост `ui_touch_bridge` (панель UI-кнопок в модальных диалогах).

### Фаза E. Оптимизации памяти (из openxray-android)
- [ ] `TextureStreamer` (бюджет GPU + LRU-выгрузка целых текстур).
- [ ] Стриминг секторов (`CSector`, `build_subspace`).
- [ ] `libtexprep.so` — конвертация текстур в ASTC на устройстве перед первым запуском.
- [ ] Авто-пресет по размеру ОЗУ в лаунчере.

---

## Сборка

### Android (Gradle + NDK)
```bash
cd android
./gradlew assembleDebug
```
Требуется Android SDK (compileSdk 34), NDK `27.0.12077973`, CMake 3.22.1.

### Windows (исходная сборка, сохраняется)
MSVC `src/engine.sln` — не ломать; весь Android-код должен быть под `#ifdef __ANDROID__` / `XR_PLATFORM_ANDROID`.

---

## Принципы порта

- **Не ломать Windows-сборку.** Всё платформенное — под явным `#ifdef`.
- **Переиспользовать openxray-android** там, где это дешевле, чем писать заново (Java-слой, texprep, стриминг, найденные баги драйверов GPU).
- **Идти от компилируемости к запуску.** Сначала собирается `xrCore`, потом `xrEngine` без рендера, потом GLES, потом игра.
- **Один шаг — один проверяемый результат.**

---

## Известные риски

1. **Рендер:** Monolith использует D3D9/10/11, которых на Android нет. Решение — перенести GL-бэкенд из openxray-android.
2. **Память:** Monolith использует агрессивные оптимизации памяти (свои аллокаторы, memory_monitor). Нужно адаптировать под Android.
3. **Потоки:** MT-версия monolith использует TBB и собственный планировщик. Для Android нужно использовать `std::thread`/`pthread`.
4. **Звук:** OpenAL-soft уже используется, но нужно адаптировать под Android audio.
5. **Текстуры:** Нужна конвертация в ASTC/ETC2 на устройстве (texprep).

---

## Ссылки

- Репозиторий: https://github.com/themrdemonized/xray-monolith
- Ветка: `all-in-one-vs2022-wpo` → `android`
- OpenXRay Android: https://github.com/OpenXRay/xray-16
- STALKER Anomaly: https://www.stalker-anomaly.com/
