"""Типы из зависимого базового класса в action_planner_inline.h.

EVALUATORS и OPERATOR_VECTOR — typedef'ы из CProblemSolver (зависимый
базовый класс). В шаблоне их нужно уточнять: typename
CActionPlanner::OPERATOR_VECTOR.

Запуск:  python3 tools/fix_action_planner_typedefs.py
"""
import re

p = 'src/xrGame/action_planner_inline.h'
s = open(p, encoding='utf-8').read()
orig = s
for name in ('EVALUATORS', 'OPERATOR_VECTOR'):
    s = re.sub(r'(?<![\w.:>])%s::' % name, 'typename CActionPlanner::%s::' % name, s)
if s != orig:
    open(p, 'w', encoding='utf-8').write(s)
    print('action_planner_inline.h: уточнены типы из базового класса')
