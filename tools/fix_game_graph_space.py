"""src/xrServerEntities/game_graph_space.h -> обёртка над версией из xrGame.

В монолите описание игрового графа лежало в src/xrServerEntities, а в
openxray — в src/xrGame (xrAICore/Navigation). После переноса стека ИИ
обе версии оказались включены одновременно, и типы (CHeader, CLevelPoint,
STerrainPlace) определялись дважды.

Оставляем обёртку: весь общий код теперь использует версию из xrGame.

Запуск:  python3 tools/fix_game_graph_space.py
"""
p = 'src/xrServerEntities/game_graph_space.h'
s = open(p, encoding='utf-8', errors='ignore').read()
if '#include "../xrGame/game_graph_space.h"' in s:
    print('уже обёртка')
else:
    open(p, 'w', encoding='utf-8').write('''#pragma once

// XR_MONOLITH_PORT: описание игрового графа перенесено в src/xrGame
// (в openxray это xrAICore/Navigation/game_graph_space.h). Здесь оставлена
// обёртка, иначе типы CHeader / CLevelPoint / STerrainPlace определялись
// дважды.

#include "../xrGame/game_graph_space.h"
''')
    print('xrServerEntities/game_graph_space.h: заменена обёрткой')
