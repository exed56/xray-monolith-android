"""Псевдоним _edge_value_type в CActionBase.

В openxray вес ребра оператора называется edge_value_type (в пространстве
GraphEngineSpace), а код монолита использует _edge_value_type без
указания пространства имён. Добавляем typedef в класс CActionBase — он
виден и производным классам.

Запуск:  python3 tools/fix_action_base_edge_value_type.py
"""
p = 'src/xrGame/action_base.h'
s = open(p, encoding='utf-8').read()
anchor = '\ttypedef GraphEngineSpace::_solver_value_type _value_type;\n'
if 'typedef GraphEngineSpace::_edge_value_type _edge_value_type;' not in s:
    if anchor in s:
        s = s.replace(anchor,
                      anchor + '\t// XR_MONOLITH_PORT: в openxray — edge_value_type.\n'
                               '\ttypedef GraphEngineSpace::_edge_value_type _edge_value_type;\n', 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('action_base.h: добавлен typedef _edge_value_type')
    else:
        print('якорь не найден')
