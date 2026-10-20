"""Точечные правки: недостающие include и константы (часть 2).

- login_manager.h: GP_UNIQUENICK_LEN определён в xrGame/StdAfx.h.
- stalker_animation_script.h: CObject (xrEngine/xr_object.h).
- inventory_upgrade.h: нужен luabind (xrServerEntities/script_space_forward.h
  не подходит) — берём pch_script.h с общим объявлением luabind.
- debug_renderer_inline.h: GEnv (Include/xrAPI/xrAPI.h).

Запуск:  python3 tools/fix_misc_includes2.py
"""
import os
import re

JOBS = {
    'src/xrGame/login_manager.h': ['StdAfx.h'],
    'src/xrGame/stalker_animation_script.h': ['../xrEngine/xr_object.h'],
    'src/xrGame/inventory_upgrade.h': ['../xrServerEntities/pch_script.h'],
    'src/xrGame/debug_renderer_inline.h': ['../Include/xrAPI/xrAPI.h'],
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
        if not m:
            # вставляем после #pragma once / #ifndef-guard
            m2 = re.search(r'#pragma once\n|#ifndef[^\n]*\n#define[^\n]*\n', s)
            if not m2:
                continue
            pos = m2.end()
        else:
            pos = m.end()
        s = s[:pos] + '#include "%s"\n' % inc + s[pos:]
        changed = True
        print('%s: +%s' % (path, inc))
    if changed:
        open(path, 'w', encoding='utf-8').write(s)
