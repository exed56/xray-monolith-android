"""Правки по итогам проверки action_planner.h.

- action_planner_inline.h: `value` — член базового класса, но в этом месте
  это локальная переменная (исправление this-> было лишним).
- path_manager_solver_inline.h: нужен graph_engine_space.h.
- graph_engine_inline.h: нужен ai_space.h (функция ai()).

Запуск:  python3 tools/fix_action_planner_misc.py
"""
import re

# 1) откат лишнего this-> перед локальной переменной value
p = 'src/xrGame/action_planner_inline.h'
s = open(p, encoding='utf-8').read()
s = s.replace('GraphEngineSpace::_solver_value_type this->value;',
              'GraphEngineSpace::_solver_value_type value;')
s = s.replace('packet.r(&this->value, sizeof(this->value));',
              'packet.r(&value, sizeof(value));')
open(p, 'w', encoding='utf-8').write(s)
print('action_planner_inline.h: this->value отменён')

# 2) path_manager_solver_inline.h — graph_engine_space.h
p = 'src/xrGame/PathManagers/path_manager_solver_inline.h'
s = open(p, encoding='utf-8').read()
if 'graph_engine_space.h' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "../graph_engine_space.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('path_manager_solver_inline.h: +graph_engine_space.h')

# 3) graph_engine_inline.h — ai_space.h
p = 'src/xrGame/graph_engine_inline.h'
s = open(p, encoding='utf-8').read()
if 'ai_space.h' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "ai_space.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('graph_engine_inline.h: +ai_space.h')
