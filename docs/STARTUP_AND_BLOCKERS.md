# Порядок запуска и блокеры Android-порта (22.10.2026)

Документ описывает, как устроен путь от `dlopen` до первого кадра и что
конкретно мешает игре запуститься. Код при подготовке документа **не
изменялся** — это только карта и список блокеров.

---

## 1. Рендер-пайплайн (кратко)

* API: **OpenGL ES 3.2** (не Vulkan).
* Рендерер: **X-Ray R2** (openxray-android, переведён с D3D9 на GLES).
  R3/R4/DX10/DX11 в Android-сборку не входят (`src/Layers/CMakeLists.txt`:
  DirectX-таргеты только под `if (WIN32)`).
* Шейдеры: **GLSL ES** (`glCreateShader/glShaderSource/glCompileShader`,
  `src/Layers/xrRenderGL/glR_Backend_Runtime.h:47`). D3D-байткод игры не
  используется. Путь: `getShaderPath() → "gl\\"`
  (`src/Layers/xrRender_R2/r2.h:407`), т.е. игра должна поставлять GLSL-порты
  в `gamedata/shaders/gl/*.vs|*.ps` (в openxray-android — 359 файлов в
  `res/{cop,cs,soc}/gamedata/shaders/gl/`).
* R2 — **deferred** с отдельным forward-проходом для alpha-blend:
  * G-буфер: `rt_Position` (RGBA16F, 8 Б) + `rt_Normal` (RGBA16F, 8 Б)
    → **16 Б/пиксель**, плюс depth D24S8 (4 Б)
    (`src/Layers/xrRenderPC_GL/gl_rendertarget.h:57-58`);
  * `rt_Color` — albedo+gloss, `rt_Accumulator` (RGBA16F, 8 Б) — результат
    отложенного света;
  * фазы: `phase_scene_prepare → phase_occq → phase_scene_begin/end →
    phase_wallmarks → phase_accumulator (deferred light) → phase_combine`;
  * forward-проход (`render_forward`, `r2_R_render.cpp:417`) — только прозрачное.

---

## 2. Что работает

* Компиляция: **0 ошибок** (2037 .o). Линковка: **0 ошибок**.
* `libxrEngine.so` (45 МБ, монолит) и `libxrEngine_oxr.so` (3.2 МБ, openxray)
  собраны, оба лежат в APK (18 МБ).
* APK установлен на телефон, раздаётся на `http://100.64.5.41:8080/monolith.apk`.
* Anomaly разложена на телефон: `/sdcard/OpenXRay/anom` (16 ГБ, .db-архивы).
* В лаунчере работает выбор движка (спиннер «Engine»).
* `.db`-архивы GSC/Monolith поддерживаются движком нативно
  (`LocatorAPI::ProcessArchive/LoadArchive/file_from_archive`).

---

## 3. Блокеры (все проверены по коду)

### B1. Падение при загрузке `.so` — до старта нашего кода
`System.loadLibrary("xrEngine")` → `.init_array` → `CUIStatsIcon::m_tex_info`
(`src/xrGame/ui/UIStatsIcon.cpp:9`) — статический массив из 16 `TEX_INFO`, в
которых лежит `FactoryPtr<IUIShader>` (`src/xrGame/ui/UIStatsIcon.h:30-34`).
Конструктор `FactoryPtr` (`src/Include/xrRender/FactoryPtr.h:35`) вызывает
`GEnv.RenderFactory->CreateUIShader()` → **`GEnv.RenderFactory == nullptr`**
→ SIGSEGV (адрес 0x0, символизировано: `FactoryPtr<IUIShader>::CreateObject()`,
`FactoryPtr.h:93`).

Проверено сканированием `.text.startup` по всем `.o`: это **единственный**
статик-объект проекта, трогающий `GEnv`.

Так как `.init_array` выполняется при `dlopen`, «починить порядком» нельзя —
нужно убрать зависимость статика от `GEnv` (вариант A в отчёте разведчика)
либо сделать `FactoryPtr` ленивым (вариант B).

### B2. `SetupEnv()` не вызывается — рендер не подключён к движку
В эталоне `openxray-android/src/xrEngine/EngineAPI.cpp:91`:
`selectedRenderer->SetupEnv(selected_mode);`
У нас `SetupEnv` только объявлен (`src/xrEngine/EngineAPI.h:50`) и определён
(`src/Layers/xrRenderPC_GL/xrRender_GL.cpp:66`) — **вызова нет нигде**.
Следствия: `GEnv.Render / RenderFactory / UIRender / DU` = `nullptr` всю
жизнь процесса; не регистрируются рендер-команды (`xrRender_initconsole()`).

### B3. Вечное ожидание в `InitEngine()`
`src/xrEngine/x_ray.cpp:198` — `while (!g_bIntroFinished) Sleep(100);`
`g_bIntroFinished` выставляется только в Windows-ветке (`x_ray.cpp:1154`);
в Android-`xray_main` — никогда (строка 870 — внутри закомментированного блока).

### B4. Неверный порядок инициализации
`x_ray.cpp`: `InitEngine()` (2216) → `Device.Initialize()` (внутри, 199) →
`Engine.External.Initialize()` (2232). Но `Device.Initialize()`
(`Device_Initialize.cpp:52`) уже дёргает `GEnv.Render->ObtainRequiredWindowFlags`.

### B5. `m_pRender` остаётся `nullptr`
`CRenderDevice::ConnectToRender()` объявлен (`device.h:367`), **не определён
ни в одном .cpp** и вызывается только в Windows-ветке (`EngineAPI.cpp:285`).
Первое использование: `device.cpp:685` `m_pRender->ClearTarget()`.

### B6. `DllMainXrGame(DLL_PROCESS_ATTACH)` не вызывается
`EngineAPI.cpp:246-257` (Android-ветка) делает `return` до Windows-блока, где
он живёт (`:292`). Не регистрируются игровые консольные команды и
luabind-аллокатор (`src/xrGame/xrGame.cpp:74-78`).

### B7. `CreateRendererList()` (без аргументов) — Windows-версия
`x_ray.cpp:2220` вызывает её до `Engine.External.Initialize()`; на Android она
даёт пустой список (assert `:474`), а наша Android-версия из-за раннего
`if (vid_quality_token != NULL) return;` (`EngineAPI.cpp:525`) список не
наполняет.

### B8. Рекурсии `this::Base::Method()` → `Method()`
`src/xrGame/GamePersistent.cpp`: 169 `OnAppStart()`, 185 `OnAppEnd()`,
215 `OnGameStart()`, 284 `OnGameEnd()`, 828 `OnFrame()` — вызовы собственного
override вместо базового. 169 — в стартовом пути, 828 — каждый кадр.

### B9. Файловая система на Android
1. `src/xrCore/xrCore.cpp:70` — `xr_strlwr(Params)` переводит **всю**
   командную строку в нижний регистр → `-game_path "/sdcard/OpenXRay/anom"`
   становится `/sdcard/openxray/anom` (на Android 11+ эмуляция регистрозависима).
2. `src/Common/PlatformLinux.inl:377` —
   `#define _sopen_s(handle, filename, ...) open(filename, O_RDONLY)`:
   возвращает fd вместо errno и **не заполняет `handle`** → чтение
   `fsgame.ltx` и всех loose-файлов < 16 КБ ломается.
3. `src/xrCore/LocatorAPI.cpp:1944` — `R_ASSERT3(!crashOnNotFound, ...)` при
   дефолте `crashOnNotFound = true` → любой отсутствующий алиас = краш.
4. `src/xrCore/FS.cpp:545` — `CFileReader` не конвертирует `\` → `/`
   (в отличие от `CVirtualFileReader`).
5. Раскладка Anomaly (`gamedata/db/**`, `db/mods`, `db/updates`) не покрыта
   fallback-сканом (`LocatorAPI.cpp:1081-1089` знает только
   `"" / mp / levels / resources / localization / patches`).
6. `assets/anomaly/fsgame.ltx` в репозитории **нет** — от него зависит вся
   разметка путей (`$game_data$`, `$app_data_root$`, `$arch_dir_mods$`…).

### B10. Лаунчер ↔ движок
1. JNI: `src/utils/texprep/jni_bridge.cpp:91` экспортирует
   `Java_org_openxray_TexPrepper_nativePrepare`, а Java-класс —
   `org.monolith.TexPrepper` → `UnsatisfiedLinkError`, подготовка текстур
   не работает.
2. `-rgl` (лаунчер шлёт всегда) движком монолита не обрабатывается.
3. `render_scale`, `rs_fps_limit`, `rs_fps_limit_in_menu` в монолитном
   движке не зарегистрированы → спиннеры разрешения/FPS не работают.
4. Двойной `-engine`: спиннер и профиль добавляют ключ каждый; `main.cpp:40`
   берёт **первый** → «Auto» фактически не означает fallback.
5. Кавычки `-game_path "..."` теряются при разбиении на argv и склейке
   обратно (`x_ray.cpp:2200`) → путь с пробелами оборвётся.
6. `ModManagerActivity` ищет `<game>/<game_mode>/mods`, а движок и лаунчер
   используют `<game>/mods` (ключ `game_mode` никто не пишет).
7. Логи движка: `xray_Player.log` в `<game>/_appdata_/logs/`, а лаунчер
   ищет `Monolith*.log` в корне игры; `memory.log`/`crash.log` движок пишет
   в жёстко зашитый `/sdcard/OpenXRay/`, лаунчер читает из
   `/storage/emulated/0/Anomaly`.
8. `extra_game_mode` лаунчер не передаёт → кнопка детектора всегда выключена.

### B11. Нет GLSL-шейдеров и оверлея в APK
`android/app/src/main/assets/` пуст → лаунчер пишет «No gamedata in APK
assets» и не кладёт ни шейдеры, ни конфиги, ни скрипты-оверлеи.

---

## 4. Отсутствующие части рендера Anomaly

* 9 блендеров (D3D9-версии лежат в `src/Layers/xrRenderPC_R2/`, в сборку не
  входят): `blender_dof`, `blender_gasmask_drops`, `blender_gasmask_dudv`,
  `blender_lut`, **`blender_nightvision`** (ПНВ!), `blender_smaa`,
  `blender_ss_sunshafts`, `blender_blur`, `blender_pp_bloom`.
* 9 файлов фаз (`src/Layers/xrRender/rendertarget_phase_*.cpp`): ночное
  видение, фейкоптика, тепловизор, DOF, LUT, газмаска, SMAA/TAA, лучи солнца,
  SSFX (SSR/вода/SSS).
* Отключено флагами под `USE_OGL`: MSAA, HDAO/HBAO, volumetric fog,
  alphaRef (заглушка), compute shaders, тесселяция, HDR10.
* Заглушки: `HOM_stub.cpp` (окклюзирующее отсечение — теряется 10-25 % FPS),
  `cpu_pipe_stub.cpp`, `dxStatsRender.*` (статистика рендера пустая),
  `dxApplicationRender.*` (экран загрузки не рисуется).
* `src/Common/compat/render_stub.h` — мёртвый код (никем не подключён) ✓.

---

## 5. Рекомендуемый порядок работ

1. Убрать зависимость статика от `GEnv` (B1) — иначе процесс не стартует.
2. Вызвать `SetupEnv(mode)` в правильном месте (B2) и переставить
   `Engine.External.Initialize()` выше `InitEngine()` (B4).
3. Починить ФС: регистр пути, `_sopen_s`, assert в `update_path`, разделитель
   путей (B9.1-4).
4. Положить `assets/anomaly/` (fsgame.ltx + GLSL-шейдеры + оверлеи) (B11).
5. Убрать вечный цикл (B3), реализовать `ConnectToRender` (B5), вызвать
   `DllMainXrGame` (B6), починить рекурсии `this::` (B8), сделать
   `CreateRendererList` Android-aware (B7).
6. Починить JNI-символ texprep и прочие расхождения лаунчера (B10).
7. Перенести 9 блендеров и 9 фаз Anomaly на GL (для ПНВ/тепловизора/3D-прицелов
   Gunslinger).
