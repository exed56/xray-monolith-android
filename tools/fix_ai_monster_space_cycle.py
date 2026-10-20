"""Разрывает цикл ai_monster_space.h <-> script_game_object.h.

ai_monster_space.h включал script_game_object.h в начале, а
script_game_object.h включает ai_monster_space.h — из-за этого
перечисления MonsterSpace (EBodyState, EMovementType, ...) оказывались
необъявленными там, где они использовались.

Решение: script_game_object.h подключается в конце ai_monster_space.h,
после определения перечислений.

Запуск:  python3 tools/fix_ai_monster_space_cycle.py
"""
p = 'src/xrGame/ai_monster_space.h'
s = open(p, encoding='utf-8').read()

inc = '#include "./script_game_object.h"\n'
if inc not in s:
    print('include не найден')
else:
    s = s.replace(inc, '', 1)
    s = s.rstrip('\n') + '\n\n' \
        '// XR_MONOLITH_PORT: подключение перенесено в конец файла: script_game_object.h\n' \
        '// включает этот файл, и при включении раньше перечисления MonsterSpace\n' \
        '// оказывались необъявленными.\n' + inc
    open(p, 'w', encoding='utf-8').write(s)
    print('ai_monster_space.h: include перенесён в конец')
