////////////////////////////////////////////////////////////////////////////
//	Module 		: graph_abstract.h
//	Created 	: 14.01.2004
//  Modified 	: 19.02.2005
//	Author		: Dmitriy Iassenev
//	Description : Graph class template
////////////////////////////////////////////////////////////////////////////

#pragma once

#include "graph_vertex.h"
#include "graph_edge.h"
#include "../Common/object_broker.h"

// XR_MONOLITH_PORT: параметры шаблона переименованы в T_* — в исходном
// monolith имена параметров совпадали с именами членов-typedef, что запрещено
// стандартом ([temp.local]/6). MSVC прощал, clang — нет.
template <
	typename T_data_type = xr_empty,
	typename T_edge_weight_type = float,
	typename T_vertex_id_type = u32,
	typename T_edge_data_type = xr_empty
>
class CGraphAbstract
{
public:
	typedef CVertex<
		T_data_type,
		T_vertex_id_type,
		CGraphAbstract
	> CVertex;

	// XR_MONOLITH_PORT: тип идентификатора вершины передаётся в ребро явно —
	// вычислить его из CVertex нельзя (тип вершины неполон, пока не
	// завершён граф).
	typedef CEdge<
		T_edge_weight_type,
		CVertex,
		T_edge_data_type,
		T_vertex_id_type
	> CEdge;

public:
	typedef xr_map<T_vertex_id_type, CVertex*> VERTICES;
	// XR_MONOLITH_PORT: EDGES задаётся напрямую, а не через CVertex::EDGES.
	//
	// Иначе возникает цикл инстанцирования: EDGES требует завершённого
	// CVertex, а CVertex::_edge_type — это «typename T_graph_type::CEdge»,
	// то есть требует завершённого CGraphAbstract. MSVC этот цикл
	// разрывал лениво, clang — нет.
	// Тип тот же: CVertex::EDGES = xr_vector<typename T_graph_type::CEdge>.
	typedef xr_vector<CEdge> EDGES;

public:
	typedef typename VERTICES::const_iterator const_vertex_iterator;
	typedef typename VERTICES::iterator vertex_iterator;
	typedef typename EDGES::const_iterator const_iterator;
	typedef typename EDGES::iterator iterator;
	typedef T_vertex_id_type _vertex_id_type;

private:
	VERTICES m_vertices;
	size_t m_edge_count;

public:
	IC CGraphAbstract();
	virtual ~CGraphAbstract();
	IC bool operator==(const CGraphAbstract& obj) const;
	IC void clear();
	IC void add_vertex(const T_data_type& data, const T_vertex_id_type& vertex_id);
	IC void remove_vertex(const T_vertex_id_type& vertex_id);
	IC void add_edge(const T_vertex_id_type& vertex_id0, const T_vertex_id_type& vertex_id1,
	                 const T_edge_weight_type& edge_weight);
	IC void add_edge(const T_vertex_id_type& vertex_id0, const T_vertex_id_type& vertex_id1,
	                 const T_edge_weight_type& edge_weight0, const T_edge_weight_type& edge_weight1);
	IC void remove_edge(const T_vertex_id_type& vertex_id0, const T_vertex_id_type& vertex_id1);
	IC u32 vertex_count() const;
	IC size_t edge_count() const;
	IC bool empty() const;
	IC const VERTICES& vertices() const;
	IC VERTICES& vertices();
	IC const CVertex* vertex(const T_vertex_id_type& vertex_id) const;
	IC CVertex* vertex(const T_vertex_id_type& vertex_id);
	IC const CEdge* edge(const T_vertex_id_type& vertex_id0, const T_vertex_id_type& vertex_id1) const;
	IC CEdge* edge(const T_vertex_id_type& vertex_id0, const T_vertex_id_type& vertex_id1);
	IC const CGraphAbstract& header() const;
	IC const T_edge_weight_type get_edge_weight(const T_vertex_id_type vertex_index0, const T_vertex_id_type vertex_index1,
	                                           const_iterator i) const;
	IC bool is_accessible(const T_vertex_id_type vertex_index) const;
	IC T_vertex_id_type const& value(T_vertex_id_type const& vertex_index, const_iterator i) const;
	IC void begin(const CVertex* vertex, const_iterator& b, const_iterator& e) const;
	IC void begin(T_vertex_id_type const& vertex_index, const_iterator& b, const_iterator& e) const;
};

template <
	typename T_data_type = xr_empty,
	typename T_edge_weight_type = float,
	typename T_vertex_id_type = u32
>
class CGraphAbstractSerialize : public CGraphAbstract<T_data_type, T_edge_weight_type, T_vertex_id_type>,
                                public IPureSerializeObject<IReader, IWriter>
{
	typedef CGraphAbstract<T_data_type, T_edge_weight_type, T_vertex_id_type> inherited;

public:
	// XR_MONOLITH_PORT: имена из зависимого базового класса при разборе
	// шаблона не ищутся (clang) — вводим их явно.
	using inherited::vertices;
	using inherited::clear;
	using inherited::VERTICES;
	using inherited::EDGES;
	using inherited::CVertex;
	using inherited::CEdge;

	// XR_MONOLITH_PORT: типы итераторов объявляем заново — using-declaration
	// для зависимого typedef'а не работает как имя типа в объявлении
	// переменной.
	typedef typename inherited::const_vertex_iterator const_vertex_iterator;
	typedef typename inherited::const_iterator const_iterator;
	typedef typename inherited::vertex_iterator vertex_iterator;
	typedef typename inherited::iterator iterator;

public:
	virtual void save(IWriter& stream);
	virtual void load(IReader& stream);
};

#include "graph_abstract_inline.h"
