"""Правки типовых расхождений MSVC → clang.

1. Чисто виртуальный метод с телом: «= 0 { ... }» — clang такой не
   принимает («initializer on function does not look like a pure-specifier»).
   Тело реализует вызов базового метода, поэтому метод делается не-чисто
   виртуальным.

2. «extra qualification on member»: объявление static-метода внутри класса
   с полным именем класса.

Запуск:  python3 tools/fix_msvc_leniency.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

n1 = n2 = 0
for dp, dn, fn in os.walk('src'):
    for f in fn:
        if not f.endswith(('.h', '.hpp', '.cpp', '.inl')):
            continue
        p = os.path.join(dp, f)
        try:
            s = open(p, encoding='utf-8', errors='ignore').read()
        except OSError:
            continue
        o = s

        # 1) чисто виртуальный метод с телом
        def fix_pure(m):
            global n1
            n1 += 1
            return m.group(1) + m.group(2)
        s = re.sub(r'(virtual\s+[^;{]*?)\s*=\s*0(\s*\{[^{}]*\})', fix_pure, s)

        # 2) лишняя квалификация внутри класса
        def fix_qual(m):
            global n2
            n2 += 1
            return m.group(1) + m.group(2)
        s = re.sub(r'^(\s*static\s+\w[\w:<>,\*&\s]*?)\b([A-Z]\w+)::(\w+\s*\()',
                    fix_qual, s, flags=re.M)

        if s != o:
            open(p, 'w', encoding='utf-8').write(s)

print('чисто виртуальных методов с телом: %d' % n1)
print('лишних квалификаций: %d' % n2)
