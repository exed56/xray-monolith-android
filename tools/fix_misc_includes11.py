"""Правки игровых заголовков: имена, базовые классы, this->.

- object_actions.h: _condition_type/_value_type — члены зависимого базового
  класса, нужен уточнённый typedef.
- game_graph_builder.h: GameGraph::CVertex в openxray — это SVertex.
- control_action.h: нужен xr_object.h (CObject) и объявления remove_links.
- zombie.h: heat_vision_zombie_cold — член базового класса (this->).
- UIGameTutorial.h: базовые классы pureFrame/pureRender — нужен xr_object.h.

Запуск:  python3 tools/fix_misc_includes11.py
"""
import os
import re

# 1) object_actions.h — уточнённые typedef'ы
p = 'src/xrGame/object_actions.h'
s = open(p, encoding='utf-8').read()
if 'typedef typename inherited::_condition_type' not in s:
    anchor = '\ttypedef CObjectActionBase<_item_type> inherited;\n'
    if anchor in s:
        s = s.replace(anchor, anchor +
                      '\t// XR_MONOLITH_PORT: типы из зависимого базового класса.\n'
                      '\ttypedef typename inherited::_condition_type _condition_type;\n'
                      '\ttypedef typename inherited::_value_type _value_type;\n', 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('object_actions.h: typedef\'ы уточнены')

# 2) game_graph_builder.h — CVertex -> SVertex
p = 'src/xrGame/game_graph_builder.h'
s = open(p, encoding='utf-8').read()
if 'GameGraph::CVertex data;' in s:
    s = s.replace('GameGraph::CVertex data;', 'GameGraph::SVertex data;')
    open(p, 'w', encoding='utf-8').write(s)
    print('game_graph_builder.h: CVertex -> SVertex')

# 3) control_action.h — include xr_object.h
p = 'src/xrGame/control_action.h'
s = open(p, encoding='utf-8').read()
if 'xr_object.h' not in s:
    m = re.search(r'#pragma once\n', s)
    if m:
        s = s[:m.end()] + '\n#include "../xrEngine/xr_object.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('control_action.h: +xr_object.h')

# 4) zombie.h — this-> для члена базового класса
p = 'src/xrGame/ai/monsters/zombie/zombie.h'
s = open(p, encoding='utf-8').read()
if re.search(r'(?<![\w.:>])heat_vision_zombie_cold\b', s):
    s = re.sub(r'(?<![\w.:>])heat_vision_zombie_cold\b', 'this->heat_vision_zombie_cold', s)
    open(p, 'w', encoding='utf-8').write(s)
    print('zombie.h: this->heat_vision_zombie_cold')

# 5) UIGameTutorial.h — базовые классы
p = 'src/xrGame/ui/UIGameTutorial.h'
s = open(p, encoding='utf-8').read()
if 'xr_object.h' not in s and 'pure.h' not in s:
    m = re.search(r'#pragma once\n|#ifndef[^\n]*\n#define[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '\n#include "../../xrEngine/xr_object.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('UIGameTutorial.h: +xr_object.h')
