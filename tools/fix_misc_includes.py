"""Точечные правки: недостающие include и константы.

- login_manager.h: GP_UNIQUENICK_LEN (задаётся в game_globals/game_cl_*).
- stalker_animation_script.h: CObject (xrEngine/xr_object.h).
- xr_ioc_cmd.h: D3DCOLOR_RGBA (src/Common/compat/d3d9.h).
- inventory_upgrade.h: luabind (скриптовые биндинги).
- debug_renderer_inline.h: CDebugRenderer.

Запуск:  python3 tools/fix_misc_includes.py
"""
import re

JOBS = {
    'src/xrGame/login_manager.h': ['game_globals.h'],
    'src/xrGame/stalker_animation_script.h': ['../xrEngine/xr_object.h'],
    'src/xrEngine/xr_ioc_cmd.h': ['../Common/compat/d3d9.h'],
    'src/xrGame/inventory_upgrade.h': ['../xrServerEntities/script_space.h'],
    'src/xrGame/debug_renderer_inline.h': ['debug_renderer.h'],
}

for path, incs in JOBS.items():
    try:
        s = open(path, encoding='utf-8').read()
    except OSError:
        print('нет файла:', path)
        continue
    changed = False
    for inc in incs:
        if ('#include "%s"' % inc) in s:
            continue
        m = re.search(r'#include[^\n]*\n', s)
        if not m:
            continue
        s = s[:m.end()] + '#include "%s"\n' % inc + s[m.end():]
        changed = True
        print('%s: +%s' % (path, inc))
    if changed:
        open(path, 'w', encoding='utf-8').write(s)
