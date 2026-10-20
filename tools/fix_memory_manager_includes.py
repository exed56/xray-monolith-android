"""Порядок включений в memory_manager_inline.h.

Файл включается из конца memory_manager.h, поэтому xr_vector (из
xrCore/_stl_extensions.h) к этому моменту может быть ещё не объявлен.
Include переносится в начало файла.

Запуск:  python3 tools/fix_memory_manager_includes.py
"""
import re

p = 'src/xrGame/memory_manager_inline.h'
s = open(p, encoding='utf-8').read()

inc = '#include "../xrCore/_stl_extensions.h"\n'
if inc not in s:
    print('include не найден')
else:
    s = s.replace(inc, '', 1)
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + inc + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('memory_manager_inline.h: include перенесён в начало')
