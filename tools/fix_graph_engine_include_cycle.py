"""Разрывает циклическое включение graph_engine.h <-> problem_solver.h.

Цепочка была такой:

    graph_engine.h -> problem_solver.h -> problem_solver_inline.h ->
    graph_engine.h (уже включён, класс CGraphEngine неполный) -> ошибка

Исправление: problem_solver.h подключается в конце graph_engine.h, уже
после определения класса CGraphEngine. Тогда в problem_solver_inline.h тип
CGraphEngine уже полный.

Запуск:  python3 tools/fix_graph_engine_include_cycle.py
"""
import re

p = 'src/xrGame/graph_engine.h'
s = open(p, encoding='utf-8').read()

top_inc = '#include "problem_solver.h"\n'
if top_inc not in s:
    print('include problem_solver.h не найден в начале файла')
else:
    s = s.replace(top_inc, '', 1)
    anchor = '#include "graph_engine_inline.h"\n'
    if anchor not in s:
        print('якорь graph_engine_inline.h не найден')
    else:
        s = s.replace(anchor, '#include "problem_solver.h"\n' + anchor, 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('graph_engine.h: problem_solver.h перенесён в конец файла')
