"""Частичные специализации CBaseLocationSelector: базовый класс.

В частичной специализации параметром является только _VertexEvaluator и
_vertex_id_type; имя графа (_Graph) фиксировано в специализации и не является
шаблонным параметром. Поэтому в списке базовых классов нужно указывать
конкретный тип графа, а не _Graph.

Запуск:  python3 tools/fix_base_location_selector_base.py
"""
import re

SPECS = {
    'src/xrGame/game_location_selector.h': 'CGameGraph',
    'src/xrGame/level_location_selector.h': 'CLevelGraph',
}

for path, graph in SPECS.items():
    s = open(path, encoding='utf-8').read()
    s2 = s.replace('''	public CAbstractLocationSelector<
		_Graph,
		_VertexEvaluator,
		_vertex_id_type
	>''', '''	public CAbstractLocationSelector<
		%s,
		_VertexEvaluator,
		_vertex_id_type
	>''' % graph)
    s2 = s2.replace('''	typedef CAbstractLocationSelector<
		_Graph,
		_VertexEvaluator,
		_vertex_id_type
	> inherited;''', '''	typedef CAbstractLocationSelector<
		%s,
		_VertexEvaluator,
		_vertex_id_type
	> inherited;''' % graph)
    if s2 != s:
        open(path, 'w', encoding='utf-8').write(s2)
        print('%s: базовый класс -> %s' % (path, graph))
