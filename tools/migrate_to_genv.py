"""Перевод кода Anomaly-движка на глобальное окружение openxray (GEnv).

После переноса слоя рендера из openxray-android глобальные указатели
Render/DU/UIRender/DRender/RenderFactory живут в GEnv (см.
src/Include/xrAPI/xrAPI.h). Код движка обращался к ним напрямую, поэтому
заменяем обращения на GEnv.Render->, GEnv.DU-> и т.д.

Каталоги openxray (xrRender, xrRenderGL, xrRenderPC_GL, xrRender_R2) не
трогаются: там уже используется GEnv.

Запуск:  python3 tools/migrate_to_genv.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
SRC = os.path.join(ROOT, 'src')

# каталоги, перенесённые из openxray — в них GEnv уже используется
SKIP_DIRS = ('Layers/xrRender', 'Layers/xrRenderGL', 'Layers/xrRenderPC_GL',
             'Layers/xrRender_R2', 'Layers/xrRenderDX10', 'Layers/xrRenderDX9',
             'Layers/xrRenderPC_R1', 'Layers/xrRenderPC_R2', 'Layers/xrRenderPC_R3',
             'Layers/xrRenderPC_R4')

NAMES = ['Render', 'UIRender', 'DRender', 'RenderFactory', 'DU']


def main():
    total = 0
    for dp, dn, fn in os.walk(SRC):
        rel = os.path.relpath(dp, SRC)
        if any(rel.startswith(s) for s in SKIP_DIRS):
            continue
        dn[:] = [d for d in dn if d != '3rd party']
        for f in sorted(fn):
            if not f.endswith(('.cpp', '.h', '.hpp', '.inl')):
                continue
            p = os.path.join(dp, f)
            t = open(p, encoding='utf-8', errors='ignore').read()
            orig = t
            for n in NAMES:
                # обращение через -> :  Render->  =>  GEnv.Render->
                t = re.sub(r'(?<![A-Za-z_0-9.])%s->' % n, 'GEnv.%s->' % n, t)
                # обращение с :: :  ::Render  =>  GEnv.Render
                t = re.sub(r'(?<![A-Za-z_0-9.])::%s(?![A-Za-z_0-9])' % n,
                           'GEnv.%s' % n, t)
            if t != orig:
                open(p, 'w', encoding='utf-8').write(t)
                total += 1
    print('изменено файлов: %d' % total)


if __name__ == '__main__':
    main()
