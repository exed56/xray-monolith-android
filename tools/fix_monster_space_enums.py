"""Убираем конфликт прямых объявлений enum с определениями в ai_monster_space.h.

В монолите перечисления MonsterSpace (EBodyState, EMovementType,
EMentalState, EObjectAction) определяются в ai_monster_space.h, а в других
заголовках они объявляются заранее как `enum X : int;`. clang считает
такое объявление конфликтом с определением («enumeration previously declared
with fixed underlying type»), если базовый тип указан явно.

Решение: вместо прямого объявления подключаем заголовок с определением.

Запуск:  python3 tools/fix_monster_space_enums.py
"""
import re

TARGETS = {
    'src/xrGame/object_handler.h': ['EObjectAction'],
    'src/xrGame/object_handler_planner.h': ['EObjectAction'],
    'src/xrGame/script_game_object.h': ['EBodyState', 'EMovementType'],
    'src/xrGame/stalker_movement_params.h': ['EBodyState', 'EMovementType', 'EMentalState'],
}

for path, names in TARGETS.items():
    s = open(path, encoding='utf-8').read()
    orig = s
    for n in names:
        s = re.sub(r'^\s*enum\s+%s\s*:\s*int\s*;\s*$' % n, '', s, flags=re.M)
    if s == orig:
        continue
    # подключаем заголовок с определениями
    if '#include "ai_monster_space.h"' not in s:
        m = re.search(r'#include[^^\n]*\n', s)
        if m:
            s = s[:m.end()] + '#include "ai_monster_space.h"\n' + s[m.end():]
    open(path, 'w', encoding='utf-8').write(s)
    print('%s: прямые объявления enum убраны' % path)
