"""Открывает typedef'ы CActionBase и добавляет include в action_planner_action_inline.h.

Типы _edge_value_type / _condition_type / _value_type из CActionBase
используются в производных классах (CActionPlannerAction) как типы
аргументов — из защищённой секции это нельзя.

Запуск:  python3 tools/fix_action_base_typedefs.py
"""
import re

p = 'src/xrGame/action_base.h'
s = open(p, encoding='utf-8').read()

old = '''protected:
	typedef GraphEngineSpace::CWorldOperator inherited;
	typedef GraphEngineSpace::CWorldProperty COperatorCondition;
	typedef GraphEngineSpace::_solver_condition_type _condition_type;
	typedef GraphEngineSpace::_solver_value_type _value_type;
	// XR_MONOLITH_PORT: в openxray — edge_value_type.
	typedef GraphEngineSpace::_edge_value_type _edge_value_type;
'''

new = '''public:
	// XR_MONOLITH_PORT: типы нужны производным классам (CActionPlannerAction
	// использует их в сигнатурах), поэтому вынесены в публичную секцию.
	typedef GraphEngineSpace::CWorldOperator inherited;
	typedef GraphEngineSpace::CWorldProperty COperatorCondition;
	typedef GraphEngineSpace::_solver_condition_type _condition_type;
	typedef GraphEngineSpace::_solver_value_type _value_type;
	typedef GraphEngineSpace::_edge_value_type _edge_value_type;

protected:
'''

if old in s:
    s = s.replace(old, new, 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('action_base.h: typedef\'ы вынесены в public')
else:
    print('шаблон не найден')

p = 'src/xrGame/action_planner_action_inline.h'
s = open(p, encoding='utf-8').read()
if 'action_planner_action.h' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "action_planner_action.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('action_planner_action_inline.h: +action_planner_action.h')
