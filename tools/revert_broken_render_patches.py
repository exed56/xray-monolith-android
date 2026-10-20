"""Откатывает правки из снапшота коллеги в файлах, которые перестали собираться.

После переноса оптимизаций из Tsifrokayf/OpenXRay-Android-src часть файлов
слоя рендера заменяется апстримной (десктопной) версией и перестаёт
компилироваться в GLES-порте. Такие файлы возвращаются к версии из
openxray-android; остальные правки остаются.

Запуск:  python3 tools/revert_broken_render_patches.py
"""
import os
import shutil
import subprocess

OPX = '/home/lesad/project/stalker-mobilw/openxray-android'
DST = '/home/lesad/project/stalker-mobilw/monolith-android'

# файлы, которые нельзя откатывать (там правки обязательны)
KEEP = {
    'src/Layers/xrRender/dxEnvironmentRender.cpp',   # фикс неба для GLES
}


def build_errors():
    out = subprocess.run(['ninja', '-C', 'build/android', '-k', '0'],
                         cwd=DST, capture_output=True, text=True).stdout
    errs = set()
    for line in out.split('\n'):
        if ' error:' in line and DST in line:
            errs.add(line.split(DST + '/')[-1].split(':')[0])
    return errs


def layer_files():
    res = []
    for root in ('src/Layers/xrRender', 'src/Layers/xrRenderGL',
                 'src/Layers/xrRenderPC_GL', 'src/Layers/xrRender_R2'):
        for dp, dn, fn in os.walk(os.path.join(DST, root)):
            for f in fn:
                if f.endswith(('.cpp', '.h', '.hpp', '.inl')):
                    res.append(os.path.relpath(os.path.join(dp, f), DST))
    return res


for it in range(8):
    errs = build_errors()
    if not errs:
        break
    # сопоставляем ошибки с файлами слоя рендера
    bad = set()
    for e in errs:
        base = os.path.basename(e)
        for rel in layer_files():
            if os.path.basename(rel) == base:
                bad.add(rel)
    bad = {b for b in bad if b not in KEEP}
    if not bad:
        print('ошибки не в слое рендера:', list(errs)[:5])
        break
    print('откатываем: %s' % sorted(bad))
    for rel in bad:
        src = os.path.join(OPX, rel)
        dst = os.path.join(DST, rel)
        if os.path.exists(src):
            shutil.copyfile(src, dst)
    subprocess.run(['ninja', '-C', 'build/android', '-k', '0'],
                   cwd=DST, capture_output=True, text=True)

print('готово')
