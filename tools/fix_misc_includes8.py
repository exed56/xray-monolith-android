"""Include'ы в inline-файлах игрового кода (продолжение).

- action_planner_action_script_inline.h: нужен action_planner_action_script.h.
- property_evaluator_member_inline.h: нужен property_evaluator_member.h.
- cover_manager_inline.h: нужен определение CCoverPoint (cover_manager.h).

Запуск:  python3 tools/fix_misc_includes8.py
"""
import os
import re

JOBS = {
    'src/xrGame/action_planner_action_script_inline.h': ['action_planner_action_script.h'],
    'src/xrGame/property_evaluator_member_inline.h': ['property_evaluator_member.h'],
    'src/xrGame/cover_manager_inline.h': ['cover_manager.h'],
}

for path, incs in JOBS.items():
    if not os.path.exists(path):
        print('нет файла:', path)
        continue
    s = open(path, encoding='utf-8').read()
    changed = False
    for inc in incs:
        if ('#include "%s"' % inc) in s:
            continue
        m = re.search(r'#include[^\n]*\n', s)
        if m:
            pos = m.end()
        else:
            m = re.search(r'#pragma once\n', s)
            if not m:
                continue
            pos = m.end()
        s = s[:pos] + '#include "%s"\n' % inc + s[pos:]
        changed = True
        print('%s: +%s' % (path, inc))
    if changed:
        open(path, 'w', encoding='utf-8').write(s)
