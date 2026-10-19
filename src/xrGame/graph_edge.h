////////////////////////////////////////////////////////////////////////////
//	Module 		: CEdge.h
//	Created 	: 14.01.2004
//  Modified 	: 19.02.2005
//	Author		: Dmitriy Iassenev
//	Description : Graph edge class template
////////////////////////////////////////////////////////////////////////////

#pragma once

// XR_MONOLITH_PORT: параметры шаблона переименованы в T_*.
//
// В исходном monolith имена параметров совпадали с именами членов-typedef
// («typedef _edge_weight_type _edge_weight_type;»). По стандарту C++ это
// запрещено: [temp.local]/6 — «A template-parameter shall not be redeclared
// within its scope». MSVC такое прощал, clang — нет.
//
// Тип идентификатора вершины вынесен в отдельный параметр шаблона и
// передаётся явно (CGraphAbstract знает его как T_vertex_id_type). Если
// вычислять его как «typename TVertex::_vertex_id_type», возникает цикл:
// вершина неполна, пока не завершён граф, а граф — пока не завершены рёбра.
template <typename T_edge_weight_type, typename T_vertex_type, typename T_vertex_id_type>
class CEdgeBase
{
public:
	typedef T_edge_weight_type _edge_weight_type;
	typedef T_vertex_type _vertex_type;
	typedef T_vertex_id_type _vertex_id_type;

private:
	_edge_weight_type m_weight;
	_vertex_type* m_vertex;

public:
	IC CEdgeBase(const _edge_weight_type& weight, _vertex_type* vertex);
	IC const _edge_weight_type& weight() const;
	IC _vertex_type* vertex() const;
	IC const _vertex_id_type& vertex_id() const;
};

template <typename T_edge_weight_type, typename T_vertex_type, typename T_edge_data_type,
		typename T_vertex_id_type = typename T_vertex_type::_vertex_id_type>
class CEdge :
	public CEdgeBase<T_edge_weight_type, T_vertex_type, T_vertex_id_type>
{
private:
	typedef CEdgeBase<T_edge_weight_type, T_vertex_type, T_vertex_id_type> inherited;

	// XR_MONOLITH_PORT: имена из зависимого базового класса при разборе
	// шаблона не ищутся (clang), поэтому вводим их явно.
	using _vertex_id_type = inherited::_vertex_id_type;
	using _edge_weight_type = inherited::_edge_weight_type;
	using _vertex_type = inherited::_vertex_type;
	using inherited::vertex;
	using inherited::weight;
	using inherited::vertex_id;

private:
	T_edge_data_type m_data;

public:
	IC CEdge(const _edge_weight_type& weight, _vertex_type* vertex);
	IC bool operator==(const _vertex_id_type& vertex_id) const;
	IC bool operator==(const CEdge& obj) const;
	IC const T_edge_data_type& data() const;
	IC T_edge_data_type& data();
};

template <typename T_edge_weight_type, typename T_vertex_type, typename T_vertex_id_type>
class CEdge<T_edge_weight_type, T_vertex_type, xr_empty, T_vertex_id_type> :
	public CEdgeBase<T_edge_weight_type, T_vertex_type, T_vertex_id_type> {
private:
	typedef CEdgeBase<T_edge_weight_type, T_vertex_type, T_vertex_id_type> inherited;
	using _vertex_id_type = inherited::_vertex_id_type;
	using _edge_weight_type = inherited::_edge_weight_type;
	using _vertex_type = inherited::_vertex_type;
	using inherited::vertex;
	using inherited::weight;
	using inherited::vertex_id;

public:
	IC CEdge(const _edge_weight_type& weight, _vertex_type* vertex);
	IC bool operator==(const _vertex_id_type& vertex_id) const;
	IC bool operator==(const CEdge& obj) const;
};

#include "graph_edge_inline.h"
