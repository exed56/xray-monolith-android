"""Переносит основной шаблон CBaseLocationSelector выше include'а inline-файла.

Цепочка была такой:

    abstract_location_selector.h
        -> abstract_location_selector_inline.h
            -> game_location_selector.h   (частичная специализация!)
        -> class CBaseLocationSelector    (основной шаблон — слишком поздно)

Специализация объявлялась раньше основного шаблона, поэтому класс считался
необъявленным, и все его члены (m_graph, m_failed, used) — необъявленными
идентификаторами.

Запуск:  python3 tools/fix_base_location_selector_order.py
"""
import re

p = 'src/xrGame/abstract_location_selector.h'
s = open(p, encoding='utf-8').read()

PRIMARY = '''template <
	typename _Graph,
	typename _VertexEvaluator,
	typename _vertex_id_type
>
class
	CBaseLocationSelector :
	public CAbstractLocationSelector<
		_Graph,
		_VertexEvaluator,
		_vertex_id_type
	>
{
};
'''

if PRIMARY not in s:
    print('основной шаблон не найден')
else:
    s = s.replace(PRIMARY, '', 1)
    anchor = '#include "abstract_location_selector_inline.h"\n'
    if anchor not in s:
        print('якорь не найден')
    else:
        comment = ('// XR_MONOLITH_PORT: основной шаблон объявлен до включения inline-файла:\n'
                   '// тот включает game_location_selector.h с частичной специализацией,\n'
                   '// и без этого порядка класс считался необъявленным.\n')
        s = s.replace(anchor, comment + PRIMARY + '\n' + anchor, 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('abstract_location_selector.h: порядок объявлений исправлен')
