"""Include'ы и имена в игровых заголовках (пачка).

- object_actions.h: _condition_type/_value_type — из базового класса.
- psy_dog.h: нужен psy_dog_aura.h (CPsyDogAura).
- zombie.h: heat_vision_zombie_cold — из заголовка зомби-зрения.
- game_graph_builder.h: GameGraph::CVertex больше нет (openxray: SVertex).
- control_action.h: нужен xr_object.h (CObject).
- wrapper_abstract_inline.h: нужен wrapper_abstract.h.
- UIGameTutorial.h: базовый класс неполный — нужен его заголовок.
- scanning_ability_inline.h: нужен scanning_ability.h.

Запуск:  python3 tools/fix_misc_includes10.py
"""
import os
import re

JOBS = {
    'src/xrGame/ai/monsters/pseudodog/psy_dog.h': ['psy_dog_aura.h'],
    'src/xrGame/ai/monsters/scanning_ability_inline.h': ['scanning_ability.h'],
    'src/xrGame/wrapper_abstract_inline.h': ['wrapper_abstract.h'],
    'src/xrGame/control_action.h': ['../xrEngine/xr_object.h'],
}

for path, incs in JOBS.items():
    if not os.path.exists(path):
        print('нет файла:', path)
        continue
    s = open(path, encoding='utf-8').read()
    changed = False
    for inc in incs:
        if ('#include "%s"' % inc) in s:
            continue
        m = re.search(r'#include[^\n]*\n', s)
        if m:
            pos = m.end()
        else:
            m = re.search(r'#pragma once\n', s)
            if not m:
                continue
            pos = m.end()
        s = s[:pos] + '#include "%s"\n' % inc + s[pos:]
        changed = True
        print('%s: +%s' % (path, inc))
    if changed:
        open(path, 'w', encoding='utf-8').write(s)
