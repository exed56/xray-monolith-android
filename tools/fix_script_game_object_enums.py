"""Убирает прямые объявления enum из script_game_object.h.

Стандарт C++ запрещает «opaque enum declaration» без базового типа
(enum X;), а с базовым типом — конфликтует с определением перечисления
в другом месте. Поэтому вместо объявлений подключаются заголовки, где
перечисления определены.

Запуск:  python3 tools/fix_script_game_object_enums.py
"""
import re

REPL = [
    (r'^namespace ALife \{ enum ERelationType; \}\n', '#include "../xrServerEntities/alife_space.h"\n'),
    (r'^namespace ScriptEntity \{ enum EActionType; \}\n', '#include "script_entity_space.h"\n'),
    (r'^namespace MovementManager \{ enum EPathType : u32; \}\n', '#include "movement_manager_space.h"\n'),
    (r'^namespace DetailPathManager \{ enum EDetailPathType; \}\n', '#include "detail_path_manager_space.h"\n'),
    (r'^namespace SightManager \{ enum ESightType; \}\n', '#include "sight_manager_space.h"\n'),
]

p = 'src/xrGame/script_game_object.h'
s = open(p, encoding='utf-8').read()
for pat, inc in REPL:
    if re.search(pat, s, re.M):
        s = re.sub(pat, inc, s, flags=re.M)
        print('заменено на', inc.strip())
open(p, 'w', encoding='utf-8').write(s)
