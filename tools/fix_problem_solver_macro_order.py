"""Приводит порядок шаблонных параметров в problem_solver_inline.h к классу.

Класс CProblemSolver объявлен в problem_solver.h с порядком параметров
(_operator_condition, _condition_state, _operator, ...), а в inline-файле
макросы TEMPLATE_SPECIALIZATION и CProblemSolverAbstract использовали
другой порядок (_operator, _condition_state). Из-за этого определения
методов относились к другой специализации.

Это расхождение присутствует и в оригинальном openxray.

Запуск:  python3 tools/fix_problem_solver_macro_order.py
"""
p = 'src/xrGame/problem_solver_inline.h'
s = open(p, encoding='utf-8').read()

old = '''#define TEMPLATE_SPECIALIZATION                                                                                  \\
    template <typename _operator_condition, typename _operator, typename _condition_state,                       \\
        typename _condition_evaluator, typename _operator_id_type, bool _reverse_search, typename _operator_ptr, \\
        typename _condition_evaluator_ptr\\
>'''

new = '''#define TEMPLATE_SPECIALIZATION                                                                                  \\
    template <typename _operator_condition, typename _condition_state, typename _operator,                       \\
        typename _condition_evaluator, typename _operator_id_type, bool _reverse_search, typename _operator_ptr, \\
        typename _condition_evaluator_ptr\\
>'''

if old in s:
    s = s.replace(old, new, 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('problem_solver_inline.h: порядок в TEMPLATE_SPECIALIZATION исправлен')
else:
    print('макрос TEMPLATE_SPECIALIZATION не найден')
