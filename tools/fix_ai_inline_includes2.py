"""Include'ы в inline-файлах стека ИИ.

- PathManagers/path_manager_solver_inline.h: нужен graph_engine_space.h
  (namespace GraphEngineSpace).
- graph_engine_inline.h: нужен ai_space.h (функция ai()) — include
  добавляется в начало файла, до определения graph_engine_search_solver.

Запуск:  python3 tools/fix_ai_inline_includes2.py
"""
import re

p = 'src/xrGame/PathManagers/path_manager_solver_inline.h'
s = open(p, encoding='utf-8').read()
if 'graph_engine_space.h' not in s:
    m = re.search(r'#pragma once\n', s)
    if m:
        s = s[:m.end()] + '\n#include "../graph_engine_space.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('path_manager_solver_inline.h: +graph_engine_space.h')

p = 'src/xrGame/graph_engine_inline.h'
s = open(p, encoding='utf-8').read()
if 'ai_space.h' not in s:
    # include должен идти до определения функции
    idx = s.find('inline bool graph_engine_search_solver')
    pos = s.rfind('#include', 0, idx)
    if pos < 0:
        pos = 0
    else:
        pos = s.find('\n', pos) + 1
    s = s[:pos] + '#include "ai_space.h"\n' + s[pos:]
    open(p, 'w', encoding='utf-8').write(s)
    print('graph_engine_inline.h: +ai_space.h')
