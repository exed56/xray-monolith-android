# Задача: перенос Anomaly-специфики рендера на GLES

Статус: слой рендера перенесён из `openxray-android` и собирается как
GLES 3.2 (см. `docs/ANDROID_PORT.md`). Осталась Anomaly-часть: 9 блендеров
и 10 фаз пост-обработки, написанных под D3D9.

Ошибок в слое рендера сейчас — 217 файлов; почти все — из этого списка.

## Контекст: что уже сделано

* `src/Layers/xrRender` — общий слой openxray (DS-graph, сектора, шейдеры,
  менеджер ресурсов). Собран, но с ошибками в перечисленных ниже файлах.
* `src/Layers/xrRenderGL` — GL-замены D3D-файлов (`glState.cpp`,
  `glTexture.cpp`, `glSH_RT.cpp`, `glHW.cpp`, …).
* `src/Layers/xrRenderPC_GL` — точка входа GL-рендера и PCH слоя
  (`stdafx.h` — общий PCH, через `-include`).
* `src/Layers/xrRender_R2` — R2-рендерер.

**PCH слоя рендера — `src/Layers/xrRenderPC_GL/stdafx.h`.** Он подключается
принудительно ко всем TU слоя (`-include`), как в openxray. Новые файлы
рендера будут видеть GL-типы, `R_Backend.h`, `Shader.h` и т.д. — добавлять
собственные `#include` не нужно.

## Список файлов

### Блендеры (Anomaly: Lm/EbB — раздельные материалы и освещение)

| файл | что делает |
|---|---|
| `src/Layers/xrRender/blenders/Blender_Lm(EbB).cpp` | основной блендер Anomaly: Lm (lightmap) и EbB (eye-blink bounce) |
| `src/Layers/xrRender/blenders/Blender_Model_EbB.cpp` | EbB для моделей |
| `src/Layers/xrRender/blenders/Blender_detail_still.cpp` | «still» для детальных объектов |
| `src/Layers/xrRender/blenders/Blender_tree.cpp` | деревья |
| `src/Layers/xrRender/blenders/Blender_Blur.cpp` | размытие |
| `src/Layers/xrRender/blenders/Blender_Screen_SET.cpp` | экранные эффекты |

Референсы: те же файлы в D3D-виде (`git show <commit>:src/Layers/xrRender/...`)
и GL-блендеры openxray в `src/Layers/xrRender/blenders/` — на них стоит
опираться по API.

### Фазы пост-обработки

`src/Layers/xrRender/rendertarget_phase_*.cpp`:

`blur`, `dof`, `gasmask_drops`, `gasmask_dudv`, `lut`, `nightvision`,
`pp_bloom`, `smaa`, `sunshafts` (и `rendertarget_phase_sunshines`).

Каждая фаза — это `phase_*.cpp` с функцией `phase_xxx()`, которая
вызывается из `R2` через `R_dsgraph_render` и пишет в render target.
В GL-версии цепочка фаз реализуется в `src/Layers/xrRender_R2/r2_rendertarget.cpp`
и `r2_rendertarget_phase_*.cpp` (они уже перенесены из openxray) — нужно
добавить вызовы Anomaly-фаз в правильном месте.

## Как писать GL-код

1. Не использовать D3D-типы: `IDirect3DDevice9`, `IDirect3DTexture9`,
   `D3DRECT`, `IDirect3DVertexBuffer9` — заменены на GL-эквиваленты.
2. Состояния — через `RCache` (это `CBackend` в `src/Layers/xrRender/R_Backend.h`),
   а не напрямую через D3D.
3. Шейдеры — через `Blender` API: `C.Blender->set_T(...)`, `C.R_...`.
4. Текстуры — `CTexture` / `ref_texture` (`src/Layers/xrRender/SH_Texture.h`).
5. Render targets — `CRT` (`src/Layers/xrRender/SH_RT.h`).

Полезно посмотреть, как сделаны те же вещи в openxray:
`src/Layers/xrRender/blenders/Blender_Recorder_GL.cpp` — GL-версия
`Blender_Recorder`; `src/Layers/xrRenderGL/glState.cpp` — состояния.

## Порядок работы (предлагаемый)

1. **Сначала один простой блендер** — `Blender_Blur` или `Blender_tree`.
   Оценить, сколько занимает перенос D3D-блендера на GL: сколько API
   приходится заменять. Это даст оценку остатка.
2. Затем `Blender_Lm(EbB)` — самый большой и самый важный (на нём весь
   вид Anomaly).
3. Потом фазы пост-обработки, начиная с `nightvision` и `dof` (их видно
   в игре).

## Проверка

Собранный APK: `./build_apk.sh`. Движок стартует, лог — `logcat -s Monolith:*`
и `/sdcard/Anomaly/memory.log`. Данные игры — см. `docs/ANDROID_ASSETS.md`.

## Что нужно от «движковой» части (меня)

Если по ходу выяснится, что движку не хватает API, которого нет в
openxray-версии, — напишите, что именно нужно. Наиболее вероятные
проблемы: интерфейс `IRender` (набор методов) и `IRender_Sector`/
`IRender_Target` — их можно расширять.
