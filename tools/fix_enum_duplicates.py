"""Убирает конфликт повторных объявлений unscoped enum.

clang (в отличие от MSVC) запрещает объявлять одно и то же имя enum в
разных областях видимости с явным базовым типом («enumeration previously
declared with fixed underlying type»). В монолите такие объявления
разбросаны по заголовкам: одно и то же имя встречается и в определении, и
в прямом объявлении («enum X : int;»).

Скрипт удаляет ТОЛЬКО прямые объявления (однострочные, заканчивающиеся
«;») и подключает заголовок, где перечисление определено. Определения
(с телом) не трогаются.

Запуск:  python3 tools/fix_enum_duplicates.py [имя ...]
"""
import os
import re
import sys

NAMES = sys.argv[1:] or [
    'EDetailPathType', 'EMovementDirection', 'ESoundTypes', 'door_state',
    'key_state', 'init_mode', 'EBodyAction', 'EMovementType',
    'EScriptMonsterMoveAction', 'EScriptMonsterSpeedParam', 'EObjectAction',
    'EBodyState', 'EMentalState', 'EPdaMsg', 'ETaskState', 'EWorldProperties',
]

ROOTS = ['src/xrGame', 'src/xrEngine', 'src/xrServerEntities', 'src/Common']


def find_all(name):
    """(файл, номер строки, текст) для всех упоминаний имени в enum-объявлениях."""
    res = []
    pat = re.compile(r'^\s*enum\s+%s\b[^\n;{]*' % re.escape(name), re.M)
    for root in ROOTS:
        for dp, dn, fn in os.walk(root):
            for f in fn:
                if not f.endswith(('.h', '.hpp')):
                    continue
                p = os.path.join(dp, f)
                s = open(p, encoding='utf-8', errors='ignore').read()
                lines = s.split('\n')
                for i, line in enumerate(lines):
                    if pat.match(line):
                        res.append((p, i + 1, line))
    return res


def add_include(path, target):
    s = open(path, encoding='utf-8', errors='ignore').read()
    rel = os.path.relpath(target, os.path.dirname(path)).replace('\\', '/')
    if not rel.startswith('.'):
        rel = './' + rel
    inc = '#include "%s"' % rel
    if inc in s:
        return False
    m = re.search(r'#include[^\n]*\n', s)
    if not m:
        return False
    s = s[:m.end()] + inc + '\n' + s[m.end():]
    open(path, 'w', encoding='utf-8').write(s)
    return True


for name in NAMES:
    decls = find_all(name)
    if len(decls) < 2:
        continue
    # определение — то, где строка не заканчивается точкой с запятой
    defs = [d for d in decls if not d[2].rstrip().endswith(';')]
    opaques = [d for d in decls if d[2].rstrip().endswith(';')]
    if not defs or not opaques:
        print('=== %s: пропущено (определений %d, прямых %d) ===' % (name, len(defs), len(opaques)))
        continue
    keep = defs[0]
    print('=== %s: определение %s:%d ===' % (name, keep[0], keep[1]))
    for p, line_no, line in opaques:
        s = open(p, encoding='utf-8', errors='ignore').read()
        lines = s.split('\n')
        del lines[line_no - 1]
        open(p, 'w', encoding='utf-8').write('\n'.join(lines))
        ok = add_include(p, keep[0])
        print('   %s:%d удалено%s' % (p, line_no, ', добавлен include' if ok else ''))
