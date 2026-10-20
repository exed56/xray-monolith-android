"""Ещё включения в игровых заголовках.

- scanning_ability.h: ref_sound (xrSound) и CObject (xr_object.h).
- wrapper_abstract_inline.h: полный тип CScriptGameObject.
- UIScriptWnd.h: базовый класс.
- game_graph_builder.h: SVertex определён в game_graph_space.h, но нужен
  также game_graph.h — проверяем порядок включений.

Запуск:  python3 tools/fix_misc_includes13.py
"""
import os
import re

JOBS = {
    'src/xrGame/ai/monsters/scanning_ability.h': ['../../xrEngine/xr_object.h'],
    'src/xrGame/wrapper_abstract_inline.h': ['script_game_object.h'],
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
