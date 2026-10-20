"""Правки игровых заголовков (продолжение).

- zombie.h: в исходниках монолита используется флаг heat_vision_zombie_cold,
  но он нигде не объявлен (ошибка в исходниках). Объявляем член класса.
- control_action.h: include xr_object.h должен идти до класса.
- game_graph_builder.h: GameGraph::SVertex -> SVertex (в openxray вершина
  графа игры — SVertex, GameGraph-версия отсутствует).
- object_actions_inline.h: нужен object_handler_space.h.
- UIGameTutorial.h: нужны luabind-объявления (скриптовый биндинг).

Запуск:  python3 tools/fix_misc_includes12.py
"""
import os
import re

# 1) zombie.h — объявляем недостающий член
p = 'src/xrGame/ai/monsters/zombie/zombie.h'
s = open(p, encoding='utf-8').read()
if 'heat_vision_zombie_cold' in s and 'bool heat_vision_zombie_cold' not in s:
    m = re.search(r'\npublic:\n', s)
    if m:
        s = s[:m.end()] + \
            '\t// XR_MONOLITH_PORT: в исходниках монолита этот флаг используется,\n' \
            '\t// но нигде не объявлен. Объявляем, чтобы код собирался.\n' \
            '\tbool heat_vision_zombie_cold = false;\n\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('zombie.h: объявлен heat_vision_zombie_cold')

# 2) control_action.h — include до класса
p = 'src/xrGame/control_action.h'
s = open(p, encoding='utf-8').read()
inc = '#include "../xrEngine/xr_object.h"\n'
if inc in s:
    s = s.replace(inc, '')
    m = re.search(r'#pragma once\n', s)
    if m:
        s = s[:m.end()] + '\n' + inc + s[m.end():]
    open(p, 'w', encoding='utf-8').write(s)
    print('control_action.h: include перенесён в начало')

# 3) game_graph_builder.h — SVertex без пространства имён
p = 'src/xrGame/game_graph_builder.h'
s = open(p, encoding='utf-8').read()
if 'GameGraph::SVertex data;' in s:
    s = s.replace('GameGraph::SVertex data;', 'SVertex data;')
    open(p, 'w', encoding='utf-8').write(s)
    print('game_graph_builder.h: GameGraph::SVertex -> SVertex')

# 4) object_actions_inline.h — object_handler_space.h
p = 'src/xrGame/object_actions_inline.h'
s = open(p, encoding='utf-8').read()
if 'object_handler_space.h' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "object_handler_space.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('object_actions_inline.h: +object_handler_space.h')
