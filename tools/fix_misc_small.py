"""Мелочи: пробел в include, класс doors::door, squad-менеджер.

- ai_monster_squad_attack.cpp: в include попал лишний пробел.
- doors_door.h: объявление класса не совпадает с определениями в .cpp
  (часть методов объявлена вне класса / под #ifdef DEBUG).
- ai_monster_squad_manager.h: нужен CObject (xr_object.h).

Запуск:  python3 tools/fix_misc_small.py
"""
import re

# 1) пробел в include
p = 'src/xrGame/ai/monsters/ai_monster_squad_attack.cpp'
s = open(p, encoding='utf-8').read()
s2 = s.replace('#include "../monsters/basemonster/base_monster.h "',
               '#include "../monsters/basemonster/base_monster.h"')
if s2 != s:
    open(p, 'w', encoding='utf-8').write(s2)
    print('ai_monster_squad_attack.cpp: убран пробел в include')

# 2) squad-менеджер: CObject
p = 'src/xrGame/ai/monsters/ai_monster_squad_manager.h'
s = open(p, encoding='utf-8').read()
if 'xr_object.h' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "../../xrEngine/xr_object.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('ai_monster_squad_manager.h: +xr_object.h')
