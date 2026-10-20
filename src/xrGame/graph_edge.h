////////////////////////////////////////////////////////////////////////////
//	Module 		: CEdge.h
//	Created 	: 14.01.2004
//  Modified 	: 19.02.2005
//	Author		: Dmitriy Iassenev
//	Description : Graph edge class template
////////////////////////////////////////////////////////////////////////////

#pragma once

// XR_MONOLITH_PORT: шаблоны графа переписаны под строгие правила C++.
//
// В исходном monolith имена параметров шаблона совпадали с именами
// членов-typedef («typedef _edge_weight_type _edge_weight_type;»). По
// стандарту C++ это запрещено: [temp.local]/6 — «A template-parameter shall
// not be redeclared within its scope». MSVC такое прощал, clang — нет.
//
// Тип идентификатора вершины вынесен в отдельный параметр шаблона: раньше
// он вычислялся как «typename TVertex::_vertex_id_type», но тип вершины на
// момент разбора шаблона ещё неполон, и clang такое не принимает.
//
// В объявлениях членов используются имена параметров шаблона (T_*), а не
// typedef'ы: имена из зависимого базового класса при разборе шаблона
// не ищутся, и явный using-declaration с ними конфликтует по правилам
// перегрузки.
template <typename T_edge_weight_type, typename T_vertex_type, typename T_vertex_id_type>
class CEdgeBase
{
public:
	typedef T_edge_weight_type _edge_weight_type;
	typedef T_vertex_type _vertex_type;
	typedef T_vertex_id_type _vertex_id_type;

private:
	T_edge_weight_type m_weight;
	T_vertex_type* m_vertex;

public:
	IC CEdgeBase(const T_edge_weight_type& weight, T_vertex_type* vertex);
	IC const T_edge_weight_type& weight() const;
	IC T_vertex_type* vertex() const;
	IC const T_vertex_id_type& vertex_id() const;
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
	using inherited::vertex;
	using inherited::weight;
	using inherited::vertex_id;
public:
	IC CEdge(const T_edge_weight_type& weight, T_vertex_type* vertex);
	IC bool operator==(const T_vertex_id_type& vertex_id) const;
	IC bool operator==(const CEdge& obj) const;
	IC const T_edge_data_type& data() const;
	IC T_edge_data_type& data();

private:
	T_edge_data_type m_data;
};

template <typename T_edge_weight_type, typename T_vertex_type, typename T_vertex_id_type>
class CEdge<T_edge_weight_type, T_vertex_type, xr_empty, T_vertex_id_type> :
	public CEdgeBase<T_edge_weight_type, T_vertex_type, T_vertex_id_type>
{
private:
	typedef CEdgeBase<T_edge_weight_type, T_vertex_type, T_vertex_id_type> inherited;

	// XR_MONOLITH_PORT: имена из зависимого базового класса при разборе
	// шаблона не ищутся (clang), поэтому вводим их явно.
	using inherited::vertex;
	using inherited::weight;
	using inherited::vertex_id;
public:
	IC CEdge(const T_edge_weight_type& weight, T_vertex_type* vertex);
	IC bool operator==(const T_vertex_id_type& vertex_id) const;
	IC bool operator==(const CEdge& obj) const;
};

#include "graph_edge_inline.h"
