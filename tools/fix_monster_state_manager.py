"""this-> в monster_state_manager_inline.h и ещё две мелочи.

CMonsterStateManager наследует CState<_Object> (зависимый базовый класс) —
обращения к его членам (execute, select_state, prev_substate, get_state)
требуют this->.

Запуск:  python3 tools/fix_monster_state_manager.py
"""
import re

MEMBERS = ['execute', 'select_state', 'prev_substate', 'get_state', 'set_state',
           'state', 'substate', 'current_state', 'time_to_execute']

p = 'src/xrGame/ai/monsters/monster_state_manager_inline.h'
s = open(p, encoding='utf-8').read()
orig = s
for m in MEMBERS:
    s = re.sub(r'(?<![\w.:>])%s\b' % re.escape(m), 'this->%s' % m, s)
if s != orig:
    open(p, 'w', encoding='utf-8').write(s)
    print('monster_state_manager_inline.h: this-> добавлен')

# squad-менеджер: CObject
p = 'src/xrGame/ai/monsters/ai_monster_squad_manager.h'
s = open(p, encoding='utf-8').read()
if 'xr_object.h' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "../../xrEngine/xr_object.h"\n' + s[m.end():]
    else:
        m = re.search(r'#pragma once\n', s)
        if m:
            s = s[:m.end()] + '\n#include "../../xrEngine/xr_object.h"\n' + s[m.end():]
    open(p, 'w', encoding='utf-8').write(s)
    print('ai_monster_squad_manager.h: +xr_object.h')
