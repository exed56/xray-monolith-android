"""Точечные правки: порядок include и this-> в базовом классе.

- stalker_animation_script.h: xr_object.h должен идти до класса (CObject
  используется в его объявлении).
- inventory_upgrade.h: обращения к члену базового класса — через this->.
- debug_renderer_inline.h: нужен IDebugRender.

Запуск:  python3 tools/fix_misc_includes3.py
"""
import re

# 1) stalker_animation_script.h — include до класса
p = 'src/xrGame/stalker_animation_script.h'
s = open(p, encoding='utf-8').read()
inc = '#include "../xrEngine/xr_object.h"\n'
if inc in s:
    s = s.replace(inc, '', 1)
    m = re.search(r'#pragma once\n', s)
    if m:
        s = s[:m.end()] + '\n' + inc + s[m.end():]
    open(p, 'w', encoding='utf-8').write(s)
    print('stalker_animation_script.h: include перенесён в начало')

# 2) inventory_upgrade.h — this-> для членов базового класса
p = 'src/xrGame/inventory_upgrade.h'
s = open(p, encoding='utf-8').read()
s2 = re.sub(r'(?<![\w.:>])parameter\b', 'this->parameter', s)
if s2 != s:
    open(p, 'w', encoding='utf-8').write(s2)
    print('inventory_upgrade.h: добавлен this->parameter')

# 3) debug_renderer_inline.h — IDebugRender
p = 'src/xrGame/debug_renderer_inline.h'
s = open(p, encoding='utf-8').read()
if 'IDebugRender' not in s.split('class')[0] and '#include "debug_render.h"' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "debug_render.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('debug_renderer_inline.h: +debug_render.h')
