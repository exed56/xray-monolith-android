# Задача: OpenGL ES бэкенд рендера для X-Ray Monolith

Задача для коллеги. Основной трек — самый большой кусок работы и главный
риск по срокам. Второй трек (низкорисковый) — в самом конце.

**Репозиторий:** <https://github.com/lesad710/xray-monolith-android> (не форк!)
**Ветка:** `main`
**Референс (рабочий GL-порт, но для openxray):** `../openxray-android`

---

## 0. Подготовка

```bash
git clone https://github.com/lesad710/xray-monolith-android.git
cd xray-monolith-android
git submodule update --init --recursive
export ANDROID_SDK_ROOT=$HOME/Android/Sdk
export ANDROID_NDK_ROOT=$ANDROID_SDK_ROOT/ndk/27.0.12077973
./build_android.sh xrCore     # сейчас работает — это база для проверок
```

Сборка идёт через `ninja` в `build/android`. Целевая платформа:
`arm64-v8a`, API 24, OpenGL ES 3.2 через SDL2.

---

## 1. Задача: собрать GL-таргет на монолитовском дереве

В `openxray-android` GL-бэкенд — это **одна библиотека из 266 файлов**,
список которой вписан руками в `src/Layers/xrRenderPC_GL/CMakeLists.txt`.
Никакого GLOB: DX11-файлы там закомментированы и подменены на `gl*`-аналоги
(`dx11MinMaxSMBlender` → `glMinMaxSMBlender`, `dx11MSAABlender` →
`glMSAABlender`).

В монолитовском дереве большинство этих файлов уже есть, но лежат в
другой раскладке:

| openxray-android | monolith |
|---|---|
| `src/Layers/xrRender_R2/*` (R2-логика) | `src/Layers/xrRenderPC_R2/*` |
| `src/Layers/xrRender/*` (общий слой) | `src/Layers/xrRender/*` — то же, но файлы переименованы под D3D-API |
| `src/Layers/xrRenderGL/*` (GL-устройство) | `src/Layers/xrRenderGL/*` — **уже есть 23 файла, но это старая версия без ASTC/KTX2** |

**Что делать:**

1. **Синхронизировать `src/Layers/xrRenderGL/`** с `openxray-android` —
   там уже сделана работа с ASTC/ETC2/KTX2, выбором контейнера по
   возможностям GPU, `glCompressedTexImage2D` без CPU-декодирования.
   Сейчас в монолитовских копиях этого нет.

2. **Перенести 36 недостающих файлов** из списка openxray-android
   (таблица соответствия ниже). Основная масса — семейство `gl_rendertarget_*`
   и `xrRender_GL.cpp`, `rgl_shaders.cpp`.

3. **Решить по файлам `r3_*`** (`r3_R_rain.cpp`, `r3_rendertarget_*.cpp`,
   `render_phase_sun.cpp`). Это DX11-конвейер openxray; в монолитовском R2
   (`src/Layers/xrRenderPC_R2/`) аналогов нет. Скорее всего они не нужны —
   но проверь по `r2_R_render.cpp`, какие фазы R2 реально вызывает.

### Файлы, которых нет в монолитовском дереве (36)

| файл из openxray-android | что делать |
|---|---|
| `gl_rendertarget.h` | перенести |
| `gl_rendertarget_accum_direct.cpp` | перенести |
| `gl_rendertarget_build_textures.cpp` | перенести |
| `gl_rendertarget_phase_combine.cpp` | перенести |
| `gl_rendertarget_phase_flip.cpp` | перенести |
| `gl_rendertarget_u_set_rt.cpp` | перенести |
| `rgl_shaders.cpp` | перенести |
| `xrRender_GL.cpp` | перенести (точка входа бэкенда) |
| `../xrRender/Blender_CLSID.h` | взять из `src/Layers/xrRender/blenders/Blender_CLSID.h` |
| `../xrRender/Blender.cpp` / `Blender.h` | взять из `src/Layers/xrRender/blenders/` |
| `../xrRender/Blender_Recorder.cpp` / `.h` | взять из `src/Layers/xrRender/blenders/` |
| `../xrRender/BufferUtils.h` | перенести |
| `../xrRender/D3DXRenderBase.cpp` / `.h` | перенести (нужны для GL-путей) |
| `../xrRender/FSkinnedTypes.h` | перенести |
| `../xrRender/light_gi.cpp` | взять из `src/Layers/xrRenderPC_R2/` |
| `../xrRender/r__sector_detect.cpp` | перенести |
| `../xrRender/r__sync_point.cpp` / `.h` | перенести |
| `../xrRender/SkeletonXSkinXW.h` | перенести |
| `../xrRender/SkeletonXSkinXW_CPP.cpp` | перенести |
| `../xrRender/SkeletonXSkinXW_SSE.cpp` | перенести (на ARM — sse2neon) |
| `../xrRender_R2/r2_R_sun_support.h` | перенести |
| `../xrRender_R2/r3_R_rain.cpp` | решить: скорее не нужно |
| `../xrRender_R2/r3_rendertarget_accum_point.cpp` | решить |
| `../xrRender_R2/r3_rendertarget_accum_spot.cpp` | решить |
| `../xrRender_R2/r3_rendertarget_create_minmaxSM.cpp` | решить |
| `../xrRender_R2/r3_rendertarget_draw_rain.cpp` | решить |
| `../xrRender_R2/r3_rendertarget_mark_msaa_edges.cpp` | решить |
| `../xrRender_R2/r3_rendertarget_phase_ssao.cpp` | решить |
| `../xrRender_R2/r3_rendertarget_phase_smap_D.cpp` | решить |
| `../xrRender_R2/r3_rendertarget_phase_occq.cpp` | решить |
| `../xrRender_R2/r3_rendertarget_phase_scene.cpp` | решить |
| `../xrRender_R2/render_phase_sun.cpp` | решить |

Остальные ~230 файлов уже есть в монолитовском дереве — их надо просто
внести в список таргета (по аналогии с `xrRenderPC_GL/CMakeLists.txt` из
openxray-android) и починить несовпадения API.

---

## 2. Задача: 9 блендеров, которых нет нигде

Это фирменные фичи Anomaly/GAMMA. В openxray-android их **нет вообще**,
взять неоткуда — писать с нуля на GLES.

Лежат в `src/Layers/xrRenderPC_R2/`:

| блендер | что делает |
|---|---|
| `blender_dof.cpp/.h` | глубина резкости |
| `blender_lut.cpp/.h` | цветокоррекция по 3D-LUT |
| `blender_nightvision.cpp/.h` | ночное зрение (ПНВ) |
| `blender_pp_bloom.cpp/.h` | постпроцесс- bloom |
| `blender_smaa.cpp/.h` | сглаживание (SMAA) |
| `blender_ss_sunshafts.cpp/.h` | объёмные лучи солнца |
| `blender_gasmask_dudv.cpp/.h` | преломление в противогазе (DUDV) |
| `blender_gasmask_drops.cpp/.h` | капли на стекле противогаза |
| `blender_bloom_build.cpp/.h` | сборка карты bloom |

Плюс соответствующие фазы рендера:
`src/Layers/xrRenderPC_R2/rendertarget_phase_{dof,lut,nightvision,pp_bloom,smaa,sunshafts,blur}.cpp`
(в openxray-android аналогов нет).

**Ориентиры:**
- D3D-реализации — в `src/Layers/xrRenderPC_R2/` и `src/Layers/xrRenderPC_R4/`
  (там есть готовые шейдеры и логика, см. `r2_rendertarget_phase_bloom.cpp`)
- GL-примеры похожих вещей — в `openxray-android`:
  `glMinMaxSMBlender.cpp`, `glMSAABlender.cpp`, `glRainBlender.cpp`
- готовые шейдеры из `gamedata/shaders/r3/` (monolith) — их можно
  скомпилировать под GLSL ES

**Не обязательно делать все сразу.** Приоритет:
1. `blender_bloom_build` + `rendertarget_phase_bloom` — нужен всегда (bloom
   в Anomaly включается по умолчанию)
2. `blender_smaa` — заметно влияет на картинку
3. `blender_nightvision` — ночь в Anomaly без него нечитаема
4. `blender_dof`, `blender_lut`, `blender_ss_sunshafts`, `blender_gasmask_*`,
   `rendertarget_phase_sunshafts` — можно отложить, выключив в настройках

---

## 3. Задача: хуки стриминга (после того, как рендер заработает)

Перенести из openxray-android в `src/Layers/xrRenderPC_R2/r2_R_render.cpp`:

- `CRender::Render()` → `BeginFrame()` / `EndFrame()` — точки, где
  TextureStreamer выгружает невидимые текстуры
- `r__sector.cpp` / `r__sector.h` — `CSector` с границами по порталам
  (центр = среднее центров порталов, радиус = max(|центр − P| + P.R) × 1.25)
- `r__dsgraph_build.cpp` → `build_subspace()` — пропуск статической геометрии
  секторов дальше `rs_streaming_radius`, только в `PHASE_NORMAL`
  (shadow-pass идёт от солнца и должен видеть всё)
- консольные переменные: `rs_texture_streaming`, `rs_texture_budget_mb`,
  `rs_level_streaming`, `rs_streaming_radius`, `rs_streaming_stats`

Полное описание — в `openxray-android/OPTIMIZATIONS_ANDROID.md`, раздел 1.2
и 1.4.

---

## 4. Определение «готово»

- `./build_android.sh` собирает `libxrEngine.so` **без ошибок** (сейчас
  компилируется, но не линкуется — это блокер по Lua, его чинит не ты)
- `libxrRender_GL.so` собирается под arm64 и линкуется
- на экране телефона: сцена грузится, видны модели, текстуры в ASTC,
  работает освещение и тени
- `r__sector_detect` / `r__dsgraph_build` собираются с поддержкой стриминга

---

## 5. Границы

**Твоя зона:** `src/Layers/**`
**Моя зона:** `src/Common/**`, `src/xrCore/**`, `src/xrGame/**`,
`src/xrServerEntities/**`, `src/3rd party/luabind/**`, `src/utils/**`

**Не трогай:**
- `src/Common/PlatformLinux.inl` и `src/Common/compat/` — на них стоит
  вся сборка (заглушки `windows.h`, `d3d9types.h`, `tbb/*`)
- `src/3rd party/luabind/**` — форк под clang, его правлю я
- CMakeLists в `src/` (кроме `src/Layers/xrRenderGL/CMakeLists.txt`)

**Работай отдельной веткой:** `git checkout -b feature/gl-backend`,
коммить понятными порциями, PR в `main`.

---

## 6. Грабли, которые уже застреляны (не переоткрывать)

- **Весь движок слит в один `libxrEngine.so`.** Модули X-Ray циклически
  зависят друг от друга (`xrEngine` ↔ `xrGame`, `xrPhysics` ↔
  `xrServerEntities`); на Windows это держалось импортами между DLL, в ELF с
  `-Wl,--no-undefined` — нет. Не пытайся разбить обратно на отдельные `.so`.

- **CRC32C через ARM ACLE** (`-march=armv8-a+crc`), а не табличный
  fallback с полиномом IEEE. Полином участвует в валидации `.db`-архивов
  и сейвов — подмена ломает совместимость.

- **LuaJIT 2.1** из `Externals/LuaJIT` (ветка `v2.1`). Вендоренный в
  monolith LuaJIT 2.0.4 не имеет бэкенда ARM64 вовсе.

- **luabind** — форк из `src/3rd party` (ForserX/luabind-latest), а не
  `Externals/luabind`. Форк добавил `luabind::functor` и другое API.

- **Регистр в include-путях.** Linux регистронезависим, Windows — нет.
  В дереве монолита ~2900 директив с неверным регистром (`ispatial.h` →
  `ISpatial.h`, `xrcore/…` → `xrCore/…`, `isheduled.h` → `ISheduled.h`).
  Я их поправил, но **новые файлы, которые ты добавишь, проверяй на
  регистр** — иначе сборка будет падать «file not found».

- **Путь с пробелом** `src/3rd party` — в CMake обязательно кавычки:
  `include_directories("${CMAKE_CURRENT_SOURCE_DIR}/3rd party")`.

- **`Blender_Lm(EbB)` вместо `Blender_LaEmB`.** В монолите другое
  разбиение блендеров на «свет/диффуз» (`Lm`) и «окружение/отражения»
  (`EbB`), в openxray — `LaEmB`. API несовместимы: придётся переписать
  привязку констант и набор шейдерных слотов.

- **`src/3rd party/luabind` включает свои заголовки как `<luabind/xxx.hpp>`**,
  а лежат вплотную к `.cpp` — include-каталогом должен быть `src/3rd party`,
  а не сам каталог `luabind`.

- **`#pragma comment(lib, …)`** на ELF попадает в секцию `.drectve`, и
  `ld.lld` начинает искать `*.lib` как файл. В новых файлах не пиши это.

---

## 7. Второй трек (параллельно, низкий риск)

Если останется время или захочешь взять что-то совсем независимое:

- **Gradle/APK.** `android/` уже есть (лаунчер, touch-оверлей, texprep,
  ZIP-импорт, менеджер модов) — но он от openxray-android и под одну игру.
  Нужно: привести к Anomaly, добавить импорт `gamedata.db0..db5`,
  поддержку модпака **GAMMA**, авто-пресет по объёму RAM.
- **texprep.** `src/utils/texprep/` переносится из openxray-android —
  конвертация DDS → ASTC 4×4 (KTX1) прямо на устройстве перед первым
  запуском, отдельный процесс `:texprep`.

Оба трека не требуют знания внутренностей движка и не блокируются
рендером.
