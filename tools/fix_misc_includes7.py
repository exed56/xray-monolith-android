"""Include'ы в inline-файлах игрового кода.

- action_planner_action_inline.h: нужен action_planner_action.h.
- level_path_manager_inline.h: нужны abstract_path_manager.h и
  restricted_object.h.
- ai_object_location_inline.h: нужен game_graph.h (CGameGraph).
- IPHWorld.h: CDB::build_callback — в openxray другой CDB, нужен
  xrCDB/CDB.h / соответствующий заголовок.

Запуск:  python3 tools/fix_misc_includes7.py
"""
import os
import re

JOBS = {
    'src/xrGame/action_planner_action_inline.h': ['action_planner_action.h'],
    'src/xrGame/level_path_manager_inline.h': ['abstract_path_manager.h', 'restricted_object.h'],
    'src/xrGame/ai_object_location_inline.h': ['game_graph.h'],
}

for path, incs in JOBS.items():
    s = open(path, encoding='utf-8').read()
    changed = False
    for inc in incs:
        if ('#include "%s"' % inc) in s:
            continue
        m = re.search(r'#include[^\n]*\n', s)
        if not m:
            continue
        s = s[:m.end()] + '#include "%s"\n' % inc + s[m.end():]
        changed = True
        print('%s: +%s' % (path, inc))
    if changed:
        open(path, 'w', encoding='utf-8').write(s)

# IPHWorld.h — build_callback в CDB
p = 'src/xrPhysics/IPHWorld.h'
s = open(p, encoding='utf-8').read()
if 'build_callback' in s and 'xrCDB' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "../xrCDB/CDB.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('IPHWorld.h: +xrCDB/CDB.h')
