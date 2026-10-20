"""Переносит правки из снапшота Tsifrokayf в слой рендера — с проверкой сборки.

Разница между openxray-android (текущая база) и снапшотом коллеги — это
оптимизации и фиксы, в том числе фикс неба для GLES (iOS/Android): без него
кубические карты неба остаются непривязанными, и небо рисуется чёрным
(«чистое небо»).

Но в снапшоте часть Android-специфичного кода заменена апстримным
(десктопным) — такие правки ломают GLES-порт. Поэтому:

  1) применяем все правки патчем;
  2) собираем;
  3) для каждого файла, который перестал компилироваться, откатываем
     правку (возвращаем версию из openxray-android) и пересобираем.

Запуск:  python3 tools/port_colleague_render_updates.py [--build]
"""
import difflib
import os
import subprocess
import sys

BUILD = '--build' in sys.argv
DRY = '--dry' in sys.argv

OPX = '/home/lesad/project/stalker-mobilw/openxray-android'
COL = '/home/lesad/project/stalker-mobilw/colleague-oxray'
DST = '/home/lesad/project/stalker-mobilw/monolith-android'

ROOTS = ['src/Layers/xrRender', 'src/Layers/xrRenderGL', 'src/Layers/xrRenderPC_GL',
         'src/Layers/xrRender_R2', 'src/Include/xrRender']


def build_errors():
    out = subprocess.run(['ninja', '-C', 'build/android', '-k', '0'],
                         cwd=DST, capture_output=True, text=True).stdout
    errs = set()
    for line in out.split('\n'):
        if ' error:' in line and DST in line:
            errs.add(line.split(DST + '/')[-1].split(':')[0])
    return errs


applied = []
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
            diff = '\n'.join(difflib.unified_diff(ta.split('\n'), tb.split('\n'),
                                                  fromfile='a/' + rel, tofile='b/' + rel,
                                                  lineterm='')) + '\n'
            if DRY:
                print('было бы применено: %s' % rel)
                continue
            p = subprocess.run(['patch', '-p1', '--forward', '--fuzz=3', '-i', '-'],
                               input=diff, text=True, cwd=DST, capture_output=True)
            if p.returncode == 0:
                applied.append(rel)
                print('применено: %s' % rel)
            else:
                print('не применено: %s' % rel)

print('применено правок: %d' % len(applied))

if BUILD and applied:
    for iteration in range(6):
        errs = build_errors()
        bad = [rel for rel in applied
               if any(e == rel or e.endswith('/' + os.path.basename(rel)) for e in errs)]
        if not bad:
            break
        print('--- откатываем правки в файлах с ошибками: %s' % bad)
        for rel in bad:
            src = os.path.join(OPX, rel)
            dst = os.path.join(DST, rel)
            if os.path.exists(src):
                import shutil
                shutil.copyfile(src, dst)
        applied = [r for r in applied if r not in bad]
        subprocess.run(['ninja', '-C', 'build/android', '-k', '0'],
                       cwd=DST, capture_output=True, text=True)
    print('осталось применённых правок: %d' % len(applied))
