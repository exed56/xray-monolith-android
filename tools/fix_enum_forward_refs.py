"""Исправления Forward reference на enum и опечатки в queued_async_method.h.

1. `enum X;` — стандарт C++ запрещает предварительное объявление enum без
   базового типа. Раньше здесь стояло `enum X; : int;` (ошибка прежней
   правки) — правильно `enum X : int;`.

2. В parameters_tuple3 конструкторе копирования вместо `copy.m_t3` было
   `copt.m_t3` — опечатка в исходниках монолита.

Запуск:  python3 tools/fix_enum_forward_refs.py
"""
import os
import re

n = 0
for dp, dn, fn in os.walk('src'):
    for f in fn:
        if not f.endswith(('.h', '.hpp', '.cpp', '.inl')):
            continue
        p = os.path.join(dp, f)
        s = open(p, encoding='utf-8', errors='ignore').read()
        s2 = re.sub(r'\benum\s+([A-Za-z_]\w*)\s*;\s*:\s*int\s*;', r'enum \1 : int;', s)
        if s2 != s:
            open(p, 'w', encoding='utf-8').write(s2)
            n += 1
            print('enum с базовым типом:', p)
print('файлов: %d' % n)

p = 'src/xrGame/queued_async_method.h'
s = open(p, encoding='utf-8').read()
if 'copt.m_t3' in s:
    s = s.replace('copt.m_t3', 'copy.m_t3')
    open(p, 'w', encoding='utf-8').write(s)
    print('queued_async_method.h: copt.m_t3 -> copy.m_t3')
