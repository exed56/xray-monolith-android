"""Добавляет include'ы к заголовкам, где удалены прямые объявления enum.

После удаления «enum X : type;» файл, где перечисление определено, должен
подключаться явно.

Запуск:  python3 tools/add_enum_def_includes.py
"""
import os
import re

ROOTS = ['src/xrGame', 'src/xrEngine', 'src/xrServerEntities', 'src/Common',
         'src/xrPhysics', 'src/xrNetServer', 'src/xrCore']

DEF = re.compile(r'^\s*enum\s+([A-Za-z_]\w*)\s*(?::[^\n{]*)?\{', re.M)
defs = {}
for root in ROOTS:
    for dp, dn, fn in os.walk(root):
        for f in fn:
            if not f.endswith(('.h', '.hpp')):
                continue
            p = os.path.join(dp, f)
            s = open(p, encoding='utf-8', errors='ignore').read()
            for m in DEF.finditer(s):
                defs.setdefault(m.group(1), p)

# файлы, где ранее были удалены объявления (по журналу правок)
TARGETS = {
    'src/xrGame/script_game_object.h': [
        'game_object_space.h', 'detail_path_manager.h', 'movement_manager.h',
        'ai_monster_space.h', 'sight_manager_space.h', 'patrol_path_manager_space.h',
        'movement_manager_space.h'],
    'src/xrGame/script_movement_action.h': ['patrol_path_manager_space.h'],
    'src/xrGame/stalker_movement_params.h': ['movement_manager_space.h'],
    'src/xrGame/alife_monster_movement_manager.h': ['movement_manager_space.h'],
    'src/xrGame/alife_monster_patrol_path_manager.h': ['patrol_path_manager_space.h'],
    'src/xrGame/movement_manager.h': ['movement_manager_space.h'],
    'src/xrGame/script_watch_action.h': ['sight_manager_space.h'],
    'src/xrGame/imotion_position.h': ['../xrPhysics/PhysicsShell.h'],
    'src/xrGame/ai/trader/trader_animation.h': ['ai_monster_space.h'],
    'src/xrGame/ai/stalker/ai_stalker.h': ['stalker_animation_names.h'],
}

for path, incs in TARGETS.items():
    if not os.path.exists(path):
        continue
    s = open(path, encoding='utf-8').read()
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
