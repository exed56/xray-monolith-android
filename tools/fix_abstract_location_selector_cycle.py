"""Разрывает цикл включений abstract_location_selector.h.

Цепочка была такой:

    abstract_location_selector.h
        -> detail_path_manager.h
            -> abstract_path_manager.h
                -> game_location_selector.h    (частичная специализация!)
                    -> abstract_location_selector.h (уже включён)

Специализация разбиралась, пока базовый класс CAbstractLocationSelector
ещё не был объявлен, — и члены (m_graph, m_failed, used) считались
необъявленными.

Решение: заголовки detail_path_manager.h и level_graph.h подключаются в
конце файла — после объявления классов.

Запуск:  python3 tools/fix_abstract_location_selector_cycle.py
"""
import re

p = 'src/xrGame/abstract_location_selector.h'
s = open(p, encoding='utf-8').read()

MOVES = ['#include "./detail_path_manager.h"\n', '#include "./level_graph.h"\n']
moved = []
for inc in MOVES:
    if inc in s:
        s = s.replace(inc, '', 1)
        moved.append(inc)

if not moved:
    print('нечего переносить')
else:
    block = ('\n// XR_MONOLITH_PORT: эти заголовки подключаются в конце файла:\n'
             '// detail_path_manager.h -> abstract_path_manager.h ->\n'
             '// game_location_selector.h (частичная специализация\n'
             '// CBaseLocationSelector), и при включении раньше базового класса\n'
             '// он ещё не был объявлен.\n' + ''.join(moved))
    s = s.rstrip('\n') + '\n' + block
    open(p, 'w', encoding='utf-8').write(s)
    print('abstract_location_selector.h: перенесено %d include' % len(moved))
