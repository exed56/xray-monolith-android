"""Ещё точечные правки (по сообщениям компилятора).

- PathManagers/path_manager_solver_inline.h: нужен problem_solver.h.
- ai_object_location_inline.h: нужен ai_object_location.h.
- property_evaluator_const.h: _value_type — член базового класса, нужен
  this-> и уточнение типа.
- game_graph_builder.h: GameGraph::CVertex больше нет (в openxray это
  SVertex) — см. отдельную правку.
- IPHWorld.h: CDB::build_callback (в openxray другой CDB).

Запуск:  python3 tools/fix_misc_includes5.py
"""
import re

JOBS = {
    'src/xrGame/PathManagers/path_manager_solver_inline.h': ['../problem_solver.h'],
    'src/xrGame/ai_object_location_inline.h': ['ai_object_location.h'],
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
