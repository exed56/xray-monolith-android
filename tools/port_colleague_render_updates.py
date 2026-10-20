"""Переносит изменения из более свежего снапшота openxray (Tsifrokayf).

Репозиторий colleague-oxray — это upstream openxray новее, чем тот, что лежит
в openxray-android. Разница в слое рендера — это как раз оптимизации и
фиксы, в том числе фикс неба для GLES (iOS/Android): без него кубические
карты неба остаются непривязанными, и небо рисуется чёрным.

Скрипт применяет разницу (openxray-android -> colleague-oxray) к копиям в
monolith-android.

Запуск:  python3 tools/port_colleague_render_updates.py [--dry]
"""
import difflib
import os
import subprocess
import sys

DRY = '--dry' in sys.argv

OPX = '/home/lesad/project/stalker-mobilw/openxray-android'
COL = '/home/lesad/project/stalker-mobilw/colleague-oxray'
DST = '/home/lesad/project/stalker-mobilw/monolith-android'

# каталоги слоя рендера
# Переносим только слой рендера: правки движка (xrEngine/xrCore) в снапшоте
# коллеги слишком широкие и ломают Anomaly-специфику.
ROOTS = ['src/Layers/xrRender', 'src/Layers/xrRenderGL', 'src/Layers/xrRenderPC_GL',
         'src/Layers/xrRender_R2', 'src/Include/xrRender']

applied = 0
skipped = 0
for root in ROOTS:
    base = os.path.join(OPX, root)
    if not os.path.isdir(base):
        continue
    for dp, dn, fn in os.walk(base):
        for f in fn:
            if not f.endswith(('.cpp', '.h', '.hpp', '.inl')):
                continue
            a = os.path.join(dp, f)
            rel = os.path.relpath(a, OPX)
            b = os.path.join(COL, rel)
            c = os.path.join(DST, rel)
            if not os.path.exists(b) or not os.path.exists(c):
                continue
            ta = open(a, encoding='utf-8', errors='ignore').read()
            tb = open(b, encoding='utf-8', errors='ignore').read()
            tc = open(c, encoding='utf-8', errors='ignore').read()
            if ta == tb or ta == tc:
                continue
            diff = list(difflib.unified_diff(ta.split('\n'), tb.split('\n'),
                                             fromfile='a/' + rel, tofile='b/' + rel, lineterm=''))
            if not diff:
                continue
            patch = '\n'.join(diff) + '\n'
            if DRY:
                print('--- %s (%d строк)' % (rel, len(diff)))
                continue
            p = subprocess.run(['patch', '-p1', '--forward', '--fuzz=3', '-i', '-'],
                               input=patch, text=True, cwd=DST,
                               capture_output=True)
            if p.returncode == 0:
                applied += 1
                print('применено: %s' % rel)
            else:
                skipped += 1
                print('НЕ применено (%s): %s' % (p.returncode, rel))

print('применено: %d, пропущено: %d' % (applied, skipped))
