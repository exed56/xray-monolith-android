"""Имена членов CProblemSolver/CActionPlanner для кода монолита.

Шаблонные параметры класса нельзя получить через `Класс::параметр`
(clang так не позволяет). Поэтому:

  * в CActionPlanner добавляются публичные псевдонимы (world_operator_type);
  * в action_planner.h ссылка на `_operator_ptr` базы заменяется на
    публичный typedef `operator_ptr`.

Запуск:  python3 tools/fix_action_planner_type_aliases.py
"""
import re

p = 'src/xrGame/action_planner.h'
s = open(p, encoding='utf-8').read()

if 'world_operator_type' not in s:
    anchor = '\tusing _operator_ptr = typename inherited::_operator_ptr;\n'
    new = ('\t// XR_MONOLITH_PORT: шаблонный параметр нельзя получить через\n'
           '\t// «Класс::параметр», поэтому публикуем под другим именем.\n'
           '\tusing world_operator_type = _world_operator;\n'
           '\tusing _operator_ptr = typename inherited::operator_ptr;\n')
    if anchor in s:
        s = s.replace(anchor, new, 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('action_planner.h: псевдонимы добавлены')
    else:
        print('якорь не найден в action_planner.h')

p = 'src/xrGame/action_planner_action.h'
s = open(p, encoding='utf-8').read()
if 'inherited_planner::world_operator_type' not in s:
    s = s.replace('using _world_operator = typename inherited_planner::_world_operator;',
                  'using _world_operator = typename inherited_planner::world_operator_type;')
    open(p, 'w', encoding='utf-8').write(s)
    print('action_planner_action.h: _world_operator исправлен')
