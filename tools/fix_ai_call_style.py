"""В монолите ai() возвращает ссылку (&CAI_Space), в openxray — указатель.

Поэтому код, перенесённый из openxray, использует ai()->..., а в монолите
нужно ai(). ....

Запуск:  python3 tools/fix_ai_call_style.py
"""
import os
import re

n = 0
for root in ('src/xrGame', 'src/xrEngine', 'src/xrServerEntities'):
    for dp, dn, fn in os.walk(root):
        for f in fn:
            if not f.endswith(('.h', '.hpp', '.cpp', '.inl')):
                continue
            p = os.path.join(dp, f)
            s = open(p, encoding='utf-8', errors='ignore').read()
            if 'ai()->' not in s:
                continue
            s2 = s.replace('ai()->', 'ai().')
            open(p, 'w', encoding='utf-8').write(s2)
            n += 1
            print('ai()-> -> ai().:', p)
print('файлов: %d' % n)
