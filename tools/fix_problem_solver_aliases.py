"""Псевдонимы членов CProblemSolver для кода монолита.

Стек ИИ перенесён из openxray, где в CProblemSolver члены называются
edge_type / condition_type / value_type / operator_ptr, а код монолита
(action_planner.h, action_planner_action.h, ...) использует имена с
подчёркиванием: _edge_type, _condition_type, _value_type, _operator_ptr.

Добавляем псевдонимы — иначе классы-наследники не находят членов базы.

Запуск:  python3 tools/fix_problem_solver_aliases.py
"""
p = 'src/xrGame/problem_solver.h'
s = open(p, encoding='utf-8').read()

ANCHOR = '''    typedef _operator_id_type edge_type;
'''
ALIASES = '''    typedef _operator_id_type edge_type;
    // XR_MONOLITH_PORT: псевдонимы для кода монолита (в openxray эти члены
    // называются без подчёркивания).
    using _edge_type = edge_type;
    using _condition_type = condition_type;
    using _value_type = value_type;
    using _operator_ptr = operator_ptr;
'''

if 'using _edge_type = edge_type;' not in s:
    if ANCHOR in s:
        s = s.replace(ANCHOR, ALIASES, 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('problem_solver.h: псевдонимы добавлены')
    else:
        print('якорь не найден')
else:
    print('уже добавлено')
