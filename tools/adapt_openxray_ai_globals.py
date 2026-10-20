"""Адаптация кода openxray к идиомам монолита.

1. GEnv.AISpace -> ai().graph_engine() (в монолите доступ к ИИ-пространству
   идёт через глобальную функцию ai(), а не через GEnv).
2. Подключение script_export_space.h там, где нужен макрос
   DECLARE_SCRIPT_REGISTER_FUNCTION.
3. Путь к profiler.h: в монолите он лежит в xrCore.

Запуск:  python3 tools/adapt_openxray_ai_globals.py
"""
import os
import re

changed = 0

# 1) GEnv.AISpace -> ai()
for root in ('src/xrGame', 'src/xrGame/PathManagers', 'src/xrGame/PatrolPath'):
    for dp, dn, fn in os.walk(root):
        for f in fn:
            if not f.endswith(('.h', '.hpp', '.cpp')):
                continue
            p = os.path.join(dp, f)
            s = open(p, encoding='utf-8', errors='ignore').read()
            if 'GEnv.AISpace' not in s:
                continue
            s2 = s.replace('GEnv.AISpace->graph_engine()', 'ai().graph_engine()')
            s2 = s2.replace('GEnv.AISpace', 'ai()')
            if s2 != s:
                open(p, 'w', encoding='utf-8').write(s2)
                changed += 1
                print('GEnv.AISpace -> ai():', p)

# 2) DECLARE_SCRIPT_REGISTER_FUNCTION -> script_export_space.h
for p in ('src/xrGame/game_graph.h', 'src/xrGame/graph_engine_space.h'):
    if not os.path.exists(p):
        continue
    s = open(p, encoding='utf-8').read()
    if 'DECLARE_SCRIPT_REGISTER_FUNCTION' not in s:
        continue
    if 'script_export_space.h' in s:
        continue
    m = re.search(r'#include[^\n]*\n', s)
    if not m:
        continue
    s = s[:m.end()] + '#include "../xrServerEntities/script_export_space.h"\n' + s[m.end():]
    open(p, 'w', encoding='utf-8').write(s)
    print('+script_export_space.h:', p)

# 3) путь к profiler.h
for root in ('src/xrGame', 'src/xrGame/PathManagers', 'src/xrGame/PatrolPath',
             'src/xrEngine', 'src/xrCore'):
    for dp, dn, fn in os.walk(root):
        for f in fn:
            if not f.endswith(('.h', '.hpp', '.cpp')):
                continue
            p = os.path.join(dp, f)
            s = open(p, encoding='utf-8', errors='ignore').read()
            if 'xrEngine/profiler.h' not in s:
                continue
            s2 = s.replace('xrEngine/profiler.h', 'xrCore/profiler.h')
            open(p, 'w', encoding='utf-8').write(s2)
            print('profiler.h:', p)

print('изменено файлов: %d' % changed)
