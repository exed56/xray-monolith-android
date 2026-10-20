////////////////////////////////////////////////////////////////////////////
//	Module 		: level_location_selector.h
//	Created 	: 02.10.2001
//  Modified 	: 18.11.2003
//	Author		: Dmitriy Iassenev
//	Description : Level location selector
////////////////////////////////////////////////////////////////////////////

#pragma once

#include "abstract_location_selector.h"
#include "level_graph.h"
#include "./level_graph.h"

// XR_MONOLITH_PORT: в оригинале объявление специализации содержало два
// шаблонных параметра, а передавались три. MSVC такое принимал, clang —
// нет: класс считался необъявленным, и его члены (m_graph, m_failed) —
// необъявленными идентификаторами.
template <
	typename _VertexEvaluator,
	typename _vertex_id_type
>
class CBaseLocationSelector<CLevelGraph,
	_VertexEvaluator,
	_vertex_id_type> :
	public CAbstractLocationSelector<
		CLevelGraph,
		_VertexEvaluator,
		_vertex_id_type
	>
{
	typedef CLevelGraph _Graph;
	typedef CAbstractLocationSelector<
		CLevelGraph,
		_VertexEvaluator,
		_vertex_id_type
	> inherited;

public:
	IC CBaseLocationSelector(CRestrictedObject* object);

protected:
	IC virtual void before_search(_vertex_id_type& vertex_id);
	IC virtual void after_search();
};

#include "level_location_selector_inline.h"
