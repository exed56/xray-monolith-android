"""Правки путей openxray в level_graph_manager.h и подключения graph_engine_space.h."""
import re

# 1) пути openxray -> локальные в level_graph_manager.h
p = 'src/xrGame/level_graph_manager.h'
s = open(p, encoding='utf-8').read()
o = s
s = s.replace('#include "xrAICore/Navigation/', '#include "')
s = s.replace('#include "xrAICore/Components/', '#include "')
s = s.replace('#include "xrCore/', '#include "../xrCore/')
s = s.replace('#include "xrEngine/', '#include "../xrEngine/')
s = s.replace('#include "xrServerEntities/', '#include "../xrServerEntities/')
if s != o:
    open(p, 'w', encoding='utf-8').write(s)
    print('level_graph_manager.h: пути исправлены')

# 2) action_base.h: +graph_engine_space.h
p = 'src/xrGame/action_base.h'
s = open(p, encoding='utf-8').read()
if 'graph_engine_space.h' not in s:
    anchor = '#include "operator_abstract.h"\n'
    if anchor in s:
        s = s.replace(anchor, anchor + '#include "graph_engine_space.h"\n', 1)
    else:
        s = s.replace('#include "action_management_config.h"',
                      '#include "action_management_config.h"\n#include "graph_engine_space.h"', 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('action_base.h: +graph_engine_space.h')
