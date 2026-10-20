"""Убирает все прямые объявления enum (enum X : type;) из заголовков.

Стандарт C++ требует, чтобы одно и то же имя unscoped enum объявлялось
только один раз: прямое объявление с базовым типом конфликтует с
определением (и наоборот). MSVC такие конфликты пропускал.

Скрипт:
  * находит все объявления вида «enum NAME : type;»;
  * находит заголовок, где перечисление определено (есть тело);
  * удаляет объявление и подключает этот заголовок.

Запуск:  python3 tools/remove_opaque_enum_decls.py [--dry]
"""
import os
import re
import sys

ROOTS = ['src/xrGame', 'src/xrEngine', 'src/xrServerEntities', 'src/Common',
         'src/xrPhysics', 'src/xrNetServer', 'src/xrCore']

DRY = '--dry' in sys.argv

# 1) собираем все объявления
DECL = re.compile(r'^(\s*)enum\s+([A-Za-z_]\w*)\s*:\s*[\w:]+(\s+[^;{]*)?;\s*$', re.M)

decls = {}   # имя -> список (файл, позиция)
for root in ROOTS:
    for dp, dn, fn in os.walk(root):
        for f in fn:
            if not f.endswith(('.h', '.hpp')):
                continue
            p = os.path.join(dp, f)
            s = open(p, encoding='utf-8', errors='ignore').read()
            for m in DECL.finditer(s):
                decls.setdefault(m.group(2), []).append((p, m.start(), m.end()))

# 2) находим, где определено (тело перечисления)
DEF = re.compile(r'^\s*enum\s+([A-Za-z_]\w*)\s*(?::[^\n{]*)?\{', re.M)
defs = {}
for root in ROOTS:
    for dp, dn, fn in os.walk(root):
        for f in fn:
            if not f.endswith(('.h', '.hpp')):
                continue
            p = os.path.join(dp, f)
            s = open(p, encoding='utf-8', errors='ignore').read()
            for m in DEF.finditer(s):
                name = m.group(1)
                if name not in defs:
                    defs[name] = p

removed = 0
for name, lst in sorted(decls.items()):
    if name not in defs:
        continue
    target = defs[name]
    for p, a, b in lst:
        if os.path.abspath(p) == os.path.abspath(target):
            continue
        s = open(p, encoding='utf-8').read()
        s = s[:a] + s[b:]
        # подключаем заголовок с определением
        rel = os.path.relpath(target, os.path.dirname(p)).replace('\\', '/')
        if not rel.startswith('.'):
            rel = './' + rel
        inc = '#include "%s"' % rel
        if inc not in s:
            m = re.search(r'#include[^\n]*\n', s)
            if m:
                s = s[:m.end()] + inc + '\n' + s[m.end():]
        if not DRY:
            open(p, 'w', encoding='utf-8').write(s)
        removed += 1
        print('%s: удалено «enum %s» (определение в %s)' % (p, name, target))

print('удалено объявлений: %d' % removed)
