"""CBaseLocationSelector: корректные частичные специализации.

Основной шаблон объявлен в abstract_location_selector.h с тремя
параметрами (_Graph, _VertexEvaluator, _vertex_id_type). В игровом и
уровневом селекторах специализации были объявлены с двумя параметрами, а
специализация передавала три — MSVC такое принимал, clang нет.

Запуск:  python3 tools/fix_base_location_selector.py
"""
import re

SPECS = {
    'src/xrGame/game_location_selector.h': 'CGameGraph',
    'src/xrGame/level_location_selector.h': 'CLevelGraph',
}

for path, graph in SPECS.items():
    s = open(path, encoding='utf-8').read()

    old = '''template <
	typename _VertexEvaluator,
	typename _vertex_id_type
>
class
	CBaseLocationSelector<
		%s,
		_VertexEvaluator,
		_vertex_id_type
	> :
	public CAbstractLocationSelector<
		%s,
		_VertexEvaluator,
		_vertex_id_type
	>
{
	typedef %s _Graph;''' % (graph, graph, graph)

    new = '''// XR_MONOLITH_PORT: в оригинале объявление специализации содержало два
// шаблонных параметра, а передавались три. MSVC такое принимал, clang —
// нет: класс считался необъявленным, и его члены (m_graph, m_failed) —
// необъявленными идентификаторами.
template <
	typename _VertexEvaluator,
	typename _vertex_id_type
>
class CBaseLocationSelector<%s,
	_VertexEvaluator,
	_vertex_id_type> :
	public CAbstractLocationSelector<
		_Graph,
		_VertexEvaluator,
		_vertex_id_type
	>
{
	typedef _Graph _GraphType;''' % graph

    if old not in s:
        print('%s: шаблон не найден' % path)
        continue

    s = s.replace(old, new, 1)
    s = s.replace('''	typedef CAbstractLocationSelector<
		%s,
		_VertexEvaluator,
		_vertex_id_type
	> inherited;''' % graph, '''	typedef CAbstractLocationSelector<
		_Graph,
		_VertexEvaluator,
		_vertex_id_type
	> inherited;''')
    open(path, 'w', encoding='utf-8').write(s)
    print('%s: специализация исправлена' % path)
