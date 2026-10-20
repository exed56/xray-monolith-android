"""Совместимость имён между кодом монолита и стеком xrAICore из openxray.

В openxray вес ребра оператора называется `edge_value_type`, а в монолите
использовалось `_edge_value_type`. Здесь добавляется псевдоним, чтобы
код монолита (action_base.h, action_base_inline.h, stalker_combat_actions.h и
др.) продолжил собираться.

Запуск:  python3 tools/fix_graph_engine_space_alias.py
"""
import os
import shutil

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

ALIAS = '''
// XR_MONOLITH_PORT: в openxray вес ребра оператора называется edge_value_type,
// в монолите — _edge_value_type. Псевдоним для совместимости.
using _edge_value_type = typename CWorldOperator::edge_value_type;
'''

p = 'src/xrGame/graph_engine_space.h'
s = open(p, encoding='utf-8').read()
if '_edge_value_type' not in s:
    anchor = 'using CWorldOperator = COperatorAbstract<CWorldProperty, _solver_dist_type>;\n'
    if anchor in s:
        s = s.replace(anchor, anchor + ALIAS, 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('graph_engine_space.h: добавлен псевдоним _edge_value_type')

# level_graph_manager.h — из openxray
src = '/home/lesad/project/stalker-mobilw/openxray-android/src/xrAICore/Navigation/level_graph_manager.h'
dst = 'src/xrGame/level_graph_manager.h'
if os.path.exists(src) and not os.path.exists(dst):
    shutil.copyfile(src, dst)
    print('скопирован level_graph_manager.h')
