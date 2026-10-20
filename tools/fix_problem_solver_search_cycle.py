"""Разрывает цикл включений через вызов поиска в решателе.

Решатель проблем (problem_solver_inline.h) вызывает
ai().graph_engine().search(...), из-за чего нужен полный тип CGraphEngine.
Но graph_engine.h включает PathManagers/path_manager.h ->
path_manager_solver.h -> problem_solver.h -> problem_solver_inline.h, и в
этой точке CGraphEngine ещё не определён.

Решение: вызов вынесен в шаблонную вспомогательную функцию,
объявленную в problem_solver_inline.h и определённую в
graph_engine_inline.h (он подключается после определения класса
CGraphEngine). Определение нужно только при инстанцировании, которое
происходит в .cpp — то есть уже после обработки всех заголовков.

Запуск:  python3 tools/fix_problem_solver_search_cycle.py
"""
import re

# 1) объявление в problem_solver_inline.h
p = 'src/xrGame/problem_solver_inline.h'
s = open(p, encoding='utf-8').read()

DECL = '''// XR_MONOLITH_PORT: вспомогательная функция поиска пути для решателя.
// Объявлена здесь, а определена в graph_engine_inline.h: так разрывается
// цикл включений graph_engine.h -> PathManagers/path_manager.h ->
// problem_solver.h -> problem_solver_inline.h -> graph_engine.h.
template <typename _Solver, typename _State, typename _Solution>
IC bool graph_engine_search_solver(const _Solver& solver, const _State& start, const _State& dest,
    _Solution* solution);

'''

if 'graph_engine_search_solver' not in s:
    anchor = '#define TEMPLATE_SPECIALIZATION'
    idx = s.find(anchor)
    if idx >= 0:
        s = s[:idx] + DECL + s[idx:]
    else:
        print('якорь не найден в', p)

    old = '''    m_failed = !ai().graph_engine().search(*this, reverse_search ? target_state() : current_state(),
        reverse_search ? current_state() : target_state(), &m_solution,
        GraphEngineSpace::CSolverBaseParameters(
            GraphEngineSpace::_solver_dist_type(-1), GraphEngineSpace::_solver_condition_type(-1), 8000));'''
    new = '''    m_failed = !graph_engine_search_solver(*this, reverse_search ? target_state() : current_state(),
        reverse_search ? current_state() : target_state(), &m_solution);'''
    if old in s:
        s = s.replace(old, new, 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('problem_solver_inline.h: вызов вынесен в graph_engine_search_solver')

# 2) определение в graph_engine_inline.h
p = 'src/xrGame/graph_engine_inline.h'
s = open(p, encoding='utf-8').read()
DEF = '''// XR_MONOLITH_PORT: определение функции поиска для решателя (см.
// problem_solver_inline.h). Здесь CGraphEngine уже определён.
template <typename _Solver, typename _State, typename _Solution>
inline bool graph_engine_search_solver(const _Solver& solver, const _State& start, const _State& dest,
    _Solution* solution)
{
    return ai().graph_engine().search(solver, start, dest, solution,
        GraphEngineSpace::CSolverBaseParameters(
            GraphEngineSpace::_solver_dist_type(-1), GraphEngineSpace::_solver_condition_type(-1), 8000));
}

'''
if 'inline bool graph_engine_search_solver' not in s:
    idx = s.find('namespace GraphEngineSpace')
    if idx < 0:
        idx = 0
    s = s[:idx] + DEF + s[idx:]
    open(p, 'w', encoding='utf-8').write(s)
    print('graph_engine_inline.h: определение graph_engine_search_solver добавлено')
