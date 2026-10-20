"""Правки monster_state_manager_inline.h и ai_monster_squad_manager.h.

- в сигнатуре force_script_state параметр называется state — this-> к нему
  неприменим (это локальный параметр, а не член базового класса);
- ai_monster_squad_manager.h не имеет include'ов, а нужен xr_object.h (CObject).

Запуск:  python3 tools/fix_monster_state_manager2.py
"""
import re

p = 'src/xrGame/ai/monsters/monster_state_manager_inline.h'
s = open(p, encoding='utf-8').read()
s = s.replace('force_script_state(EMonsterState this->state)',
              'force_script_state(EMonsterState state)')
s = s.replace('this->select_state(this->state);', 'this->select_state(state);')
open(p, 'w', encoding='utf-8').write(s)
print('monster_state_manager_inline.h: сигнатура исправлена')

p = 'src/xrGame/ai/monsters/ai_monster_squad_manager.h'
s = open(p, encoding='utf-8').read()
if 'xr_object.h' not in s:
    m = re.search(r'#pragma once\n', s)
    if m:
        s = s[:m.end()] + '\n#include "../../xrEngine/xr_object.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('ai_monster_squad_manager.h: +xr_object.h')
