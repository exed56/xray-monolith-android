"""Добавляет this-> в action_planner_inline.h.

CActionPlanner наследует CProblemSolver<...> — зависимый базовый класс.
По [temp.dep.candidate] unqualified-имена из базового класса в шаблоне не
находятся: MSVC искал, clang — нет.

Запуск:  python3 tools/fix_action_planner_this.py
"""
import re

MEMBERS = [
    'm_failed', 'm_actuality', 'm_solution_changed', 'm_solution', 'm_operators',
    'm_evaluators', 'm_target_state', 'm_current_state', 'm_temp', 'm_applied',
    'actual', 'solution', 'get_operator', 'edge_value', 'set_operator',
    'add_operator', 'remove_operator', 'clear_operators', 'goal_state',
    'target_state', 'current_state', 'estimate_edge_weight', 'solve', 'setup',
    'init', 'value', 'begin', 'is_goal_reached', 'is_accessible',
    'validate_properties', 'get_edge_weight',
]

p = 'src/xrGame/action_planner_inline.h'
s = open(p, encoding='utf-8').read()
orig = s
for m in MEMBERS:
    s = re.sub(r'(?<![\w.:>])%s\b' % re.escape(m), 'this->%s' % m, s)
if s != orig:
    open(p, 'w', encoding='utf-8').write(s)
    print('action_planner_inline.h: добавлен this->')
