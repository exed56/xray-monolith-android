"""Добавляет include по таблице «символ -> заголовок» (вторая волна).

Первая волна (tools/add_includes_by_symbol.py) закрыла базовые случаи.
Здесь — символы, которые встречаются в игровом коде и требуют конкретных
заголовков движка.

Запуск:  python3 tools/add_includes_by_symbol2.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

MAP = {
    'r_float':        'xrCore/xr_ini.h',
    'r_u32':          'xrCore/xr_ini.h',
    'r_string':       'xrCore/xr_ini.h',
    'pGameIni':       'xrEngine/xr_ini.h',
    'pSettings':      'xrEngine/xr_ini.h',
    'CLevelGraph':    'xrGame/level_graph.h',
    'm_graph':        'xrGame/level_graph.h',
    'CGraphEngine':   'xrGame/level_graph.h',
    'get_state_current': 'xrGame/ai/monsters/monsters_base.h',
    'select_state':   'xrGame/ai/monsters/monsters_base.h',
    'm_failed':       'xrGame/detail_path_manager.h',
    'm_storage':      'xrGame/ai/ai_storage.h',
    'angle_normalize': 'xrCore/vector.h',
    '_abs':           'xrCore/_std_extensions.h',
    'CGameMtlLibrary': 'xrEngine/GameMtlLib.h',
    'GMLibrary':      'xrEngine/GameMtlLib.h',
    'CLevel':         'xrGame/level.h',
    'CGameObject':    'xrGame/GameObject.h',
    'CPhysicObject':  'xrGame/PhysicObject.h',
    'CInventoryItem': 'xrGame/inventory_item.h',
    'CWeapon':        'xrGame/weapon.h',
    'CActor':         'xrGame/Actor.h',
    'CCustomZone':    'xrGame/CustomZone.h',
    'CSpaceRestrictor': 'xrGame/space_restrictor.h',
    'ISpaceRestriction': 'xrGame/space_restriction.h',
}

# каталоги, в которых ищем заголовок
SEARCH = ['src/xrCore', 'src/xrEngine', 'src/xrGame', 'src/xrServerEntities',
          'src/xrPhysics', 'src/xrParticles', 'src/xrSound', 'src/Include',
          'src/Include/xrRender', 'src/Layers/xrRender', 'src/Common']


def find_file(rel):
    for d in SEARCH:
        p = os.path.join(d, rel)
        if os.path.isfile(p):
            return p
    return None


def rel_include(from_dir, target):
    rel = os.path.relpath(target, from_dir).replace('\\', '/')
    if not rel.startswith('.'):
        rel = './' + rel
    return rel


def main():
    total = 0
    files = 0
    for dp, dn, fn in os.walk('src'):
        dn[:] = [d for d in dn if d not in ('.git',)]
        for f in sorted(fn):
            if not f.endswith(('.cpp', '.h', '.hpp', '.inl')):
                continue
            p = os.path.join(dp, f)
            t = open(p, encoding='utf-8', errors='ignore').read()
            orig = t
            for sym, rel in MAP.items():
                if not re.search(r'\b%s\b' % re.escape(sym), t):
                    continue
                target = find_file(rel)
                if not target:
                    continue
                base = os.path.basename(target)
                if re.search(r'#include\s*"[^"]*%s"' % re.escape(base), t):
                    continue
                lines = t.split('\n')
                idx = None
                for i, l in enumerate(lines[:40]):
                    if l.startswith('#include'):
                        idx = i
                if idx is None:
                    for i, l in enumerate(lines[:40]):
                        if l.startswith('#pragma once'):
                            idx = i
                            break
                if idx is None:
                    continue
                lines.insert(idx + 1, '#include "%s"' % rel_include(dp, target))
                t = '\n'.join(lines)
                total += 1
            if t != orig:
                open(p, 'w', encoding='utf-8').write(t)
                files += 1
    print('добавлено include: %d (файлов: %d)' % (total, files))


if __name__ == '__main__':
    main()
