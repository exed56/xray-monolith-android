"""Доставляет недостающие файлы из openxray/xrAICore/Navigation в src/xrGame.

В openxray часть заголовочных файлов ИИ лежит в подкаталоге
xrAICore/Navigation, а в монолите все файлы xrGame лежат в одной папке.
Скрипт копирует те файлы, которых нет, и переписывает пути include
xrAICore/... на локальные.

Запуск:  python3 tools/sync_xraicore_navigation.py
"""
import os
import re
import shutil

OPX = '/home/lesad/project/stalker-mobilw/openxray-android/src/xrAICore/Navigation'
MINE = 'src/xrGame'

REPL = [
    ('#include "xrAICore/Navigation/', '#include "'),
    ('#include "xrAICore/Components/', '#include "'),
    ('#include "xrCore/', '#include "../xrCore/'),
    ('#include "xrEngine/', '#include "../xrEngine/'),
    ('#include "xrServerEntities/', '#include "../xrServerEntities/'),
    ('#include "xrParticles/', '#include "../xrParticles/'),
    ('#include "xrPhysics/', '#include "../xrPhysics/'),
    ('#include "Common/', '#include "../Common/'),
    ('#include "Include/', '#include "../Include/'),
]


def fix_paths(text):
    for a, b in REPL:
        text = text.replace(a, b)
    return text


copied = []
for f in sorted(os.listdir(OPX)):
    src = os.path.join(OPX, f)
    if not os.path.isfile(src) or not f.endswith(('.h', '.hpp')):
        continue
    dst = os.path.join(MINE, f)
    if os.path.exists(dst):
        continue
    shutil.copyfile(src, dst)
    s = open(dst, encoding='utf-8', errors='ignore').read()
    s2 = fix_paths(s)
    if s2 != s:
        open(dst, 'w', encoding='utf-8').write(s2)
    copied.append(f)

print('скопировано: %d' % len(copied))
for f in copied:
    print('  ' + f)
