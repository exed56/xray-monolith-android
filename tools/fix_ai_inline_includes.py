"""Добавляет недостающие include в inline-файлы ИИ.

- problem_solver_inline.h: нужен полный тип CGraphEngine (вызов
  ai().graph_engine()).
- memory_manager_inline.h: нужен CMemoryManager.

Запуск:  python3 tools/fix_ai_inline_includes.py
"""
import re

JOBS = {
    'src/xrGame/problem_solver_inline.h': ['graph_engine.h'],
    'src/xrGame/memory_manager_inline.h': ['memory_manager.h'],
}

for path, incs in JOBS.items():
    s = open(path, encoding='utf-8').read()
    changed = False
    for inc in incs:
        if '#include "%s"' % inc in s:
            continue
        m = re.search(r'#include[^\n]*\n', s)
        if not m:
            continue
        s = s[:m.end()] + '#include "%s"\n' % inc + s[m.end():]
        changed = True
        print('%s: +%s' % (path, inc))
    if changed:
        open(path, 'w', encoding='utf-8').write(s)
