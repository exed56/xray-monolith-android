"""Доработка inline-файлов игрового кода.

- action_planner_action_script_inline.h: нужен script_game_object.h.
- property_evaluator_member_inline.h: обращения к членам зависимого базового
  класса — через this->.
- cover_manager_inline.h: нужен cover_point.h (полный тип CCoverPoint).

Запуск:  python3 tools/fix_misc_includes9.py
"""
import re

p = 'src/xrGame/action_planner_action_script_inline.h'
s = open(p, encoding='utf-8').read()
if 'script_game_object.h' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "script_game_object.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('action_planner_action_script_inline.h: +script_game_object.h')

p = 'src/xrGame/property_evaluator_member_inline.h'
s = open(p, encoding='utf-8').read()
for m in ('m_evaluator_name', 'm_storage', 'm_object'):
    s = re.sub(r'(?<![\w.:>])%s\b' % re.escape(m), 'this->%s' % m, s)
open(p, 'w', encoding='utf-8').write(s)
print('property_evaluator_member_inline.h: this-> добавлен')

p = 'src/xrGame/cover_manager_inline.h'
s = open(p, encoding='utf-8').read()
if 'cover_point.h' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "cover_point.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('cover_manager_inline.h: +cover_point.h')
