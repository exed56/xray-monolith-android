"""Синхронизация подкаталогов PathManagers и PatrolPath из openxray/xrAICore.

В openxray менеджеры путей лежат в подкаталогах xrAICore/Navigation/
PathManagers и PatrolPath, а в монолите — прямо в src/xrGame (старая
версия). Чтобы определения классов не дублировались:

  * подкаталоги копируются как есть (с исправленными путями include);
  * файлы верхнего уровня в src/xrGame заменяются обёртками, которые
    подключают версию из подкаталога.

Имя файла может встречаться в обоих подкаталогах — тогда выбирается
PathManagers (patrol_* файлы в openxray лежат в PatrolPath, но в монолите
уже есть свои patrol_path_manager.h, которые остаются как есть).

Запуск:  python3 tools/sync_xraicore_subdirs.py
"""
import os
import shutil

OPX = '/home/lesad/project/stalker-mobilw/openxray-android/src/xrAICore/Navigation'
MINE = 'src/xrGame'

REPL = [
    ('#include "xrAICore/Navigation/PathManagers/', '#include "../'),
    ('#include "xrAICore/Navigation/PatrolPath/', '#include "../'),
    ('#include "xrAICore/Navigation/', '#include "../'),
    ('#include "xrAICore/Components/', '#include "../'),
    ('#include "xrCore/', '#include "../../xrCore/'),
    ('#include "xrEngine/', '#include "../../xrEngine/'),
    ('#include "xrServerEntities/', '#include "../../xrServerEntities/'),
    ('#include "xrParticles/', '#include "../../xrParticles/'),
    ('#include "xrPhysics/', '#include "../../xrPhysics/'),
    ('#include "Common/', '#include "../../Common/'),
    ('#include "Include/', '#include "../../Include/'),
    ('#include "PathManagers/', '#include "'),
    ('#include "PatrolPath/', '#include "'),
]


def fix_paths(text):
    for a, b in REPL:
        text = text.replace(a, b)
    return text


copied = 0
present = {}
for sub in ('PathManagers', 'PatrolPath'):
    sdir = os.path.join(OPX, sub)
    ddir = os.path.join(MINE, sub)
    if not os.path.isdir(sdir):
        continue
    os.makedirs(ddir, exist_ok=True)
    for f in sorted(os.listdir(sdir)):
        src = os.path.join(sdir, f)
        if not os.path.isfile(src):
            continue
        dst = os.path.join(ddir, f)
        shutil.copyfile(src, dst)
        s = open(dst, encoding='utf-8', errors='ignore').read()
        s2 = fix_paths(s)
        if s2 != s:
            open(dst, 'w', encoding='utf-8').write(s2)
        copied += 1
        present.setdefault(f, sub)
        if sub == 'PathManagers':
            present[f] = 'PathManagers'
print('скопировано файлов в подкаталоги: %d' % copied)

for f, sub in sorted(present.items()):
    if not f.endswith(('.h', '.hpp')):
        continue
    top = os.path.join(MINE, f)
    if not os.path.exists(top):
        continue
    s = open(top, encoding='utf-8', errors='ignore').read()
    inc = '#include "%s/%s"' % (sub, f)
    if inc in s:
        continue
    open(top, 'w', encoding='utf-8').write(
        '#pragma once\n\n'
        '// XR_MONOLITH_PORT: реализация перенесена в openxray\n'
        '// (xrAICore/Navigation/%s/%s). Здесь оставлена обёртка, иначе\n'
        '// определения классов дублировались бы.\n\n'
        '%s\n' % (sub, f, inc))
    print('обёртка: src/xrGame/%s -> %s/%s' % (f, sub, f))
