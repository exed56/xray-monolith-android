"""Обновляет слой рендера из снапшота Tsifrokayf/OpenXRay-Android-src.

Снапшот коллеги — это более свежий upstream openxray с уже готовым
GLES-портом. В нём есть то, чего не было в openxray-android:

  * фикс неба для GLES (iOS/Android) в dxEnvironmentRender.cpp — без него
    кубические карты неба остаются непривязанными, и небо рисуется чёрным
    (это «чистое небо»);
  * фазы рендера солнца/теней нового образца (render_phase_sun.cpp,
    render_phase_sun_old.cpp) — тени «Зова Припяти» (CoP) и «чистого неба»
    (Clear Sky), то есть режимы каскадов теней SOC/CS/COP;
  * оптимизации в r__dsgraph_build, r__occlusion, light.cpp, Light_DB.cpp,
    R_Backend_Runtime, BufferUtils и др.

Скрипт копирует каталоги xrRenderGL, xrRenderPC_GL, xrRender_R2 целиком и
те файлы общего слоя xrRender, которые отличаются.

Запуск:  python3 tools/update_render_from_colleague.py [--dry]
"""
import filecmp
import os
import shutil
import sys

DRY = '--dry' in sys.argv

COL = '/home/lesad/project/stalker-mobilw/colleague-oxray'
DST = '/home/lesad/project/stalker-mobilw/monolith-android'

DIRS = ['src/Layers/xrRenderGL', 'src/Layers/xrRenderPC_GL', 'src/Layers/xrRender_R2']
# общий слой: копируем только отличающиеся файлы
SHARED = ['src/Layers/xrRender']

copied = 0
for d in DIRS:
    src = os.path.join(COL, d)
    dst = os.path.join(DST, d)
    if not os.path.isdir(src):
        continue
    os.makedirs(dst, exist_ok=True)
    for f in sorted(os.listdir(src)):
        s = os.path.join(src, f)
        if not os.path.isfile(s):
            continue
        t = os.path.join(dst, f)
        if os.path.exists(t) and filecmp.cmp(s, t, shallow=False):
            continue
        if DRY:
            print('скопировать: %s/%s' % (d, f))
        else:
            shutil.copyfile(s, t)
        copied += 1

for d in SHARED:
    src = os.path.join(COL, d)
    dst = os.path.join(DST, d)
    if not os.path.isdir(src):
        continue
    for dp, dn, fn in os.walk(src):
        for f in fn:
            s = os.path.join(dp, f)
            if not os.path.isfile(s):
                continue
            rel = os.path.relpath(s, COL)
            t = os.path.join(DST, rel)
            if os.path.exists(t) and filecmp.cmp(s, t, shallow=False):
                continue
            os.makedirs(os.path.dirname(t), exist_ok=True)
            if DRY:
                print('скопировать: %s' % rel)
            else:
                shutil.copyfile(s, t)
            copied += 1

print('скопировано файлов: %d' % copied)
