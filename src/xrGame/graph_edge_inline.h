////////////////////////////////////////////////////////////////////////////
//	Module 		: graph_edge_inline.h
//	Created 	: 14.01.2004
//  Modified 	: 19.02.2005
//	Author		: Dmitriy Iassenev
//	Description : Graph edge class template inline functions
////////////////////////////////////////////////////////////////////////////

#pragma once

// XR_MONOLITH_PORT: у CEdgeBase три параметра шаблона (тип идентификатора
// вершины вынесен в параметр), здесь должен быть полный список.
// XR_MONOLITH_PORT: имена параметров шаблона переименованы в T_* (см.
// graph_edge.h) — здесь они должны совпадать.
#define TEMPLATE_SPECIALIZATION template <\
	typename T_edge_weight_type,\
	typename T_vertex_type,\
	typename T_vertex_id_type\
>

#define CSGraphEdge CEdgeBase<T_edge_weight_type,T_vertex_type,T_vertex_id_type>

TEMPLATE_SPECIALIZATION
IC CSGraphEdge::CEdgeBase(const T_edge_weight_type& weight, T_vertex_type* vertex)
{
	m_weight = weight;
	VERIFY(vertex);
	m_vertex = vertex;
}

TEMPLATE_SPECIALIZATION
IC const CSGraphEdge::_edge_weight_type&CSGraphEdge::weight() const
{
	return (m_weight);
}

TEMPLATE_SPECIALIZATION
IC typename CSGraphEdge::_vertex_type*CSGraphEdge::vertex() const
{
	return (m_vertex);
}

TEMPLATE_SPECIALIZATION
IC const typename CSGraphEdge::_vertex_id_type&CSGraphEdge::vertex_id() const
{
	return (vertex()->vertex_id());
}

#undef TEMPLATE_SPECIALIZATION
#undef CSGraphEdge

////////////////////////////////////////////////////////////////////////////
// class CEdge
////////////////////////////////////////////////////////////////////////////

#define TEMPLATE_SPECIALIZATION template <\
	typename T_edge_weight_type,\
	typename T_vertex_type,\
	typename T_edge_data_type,\
	typename T_vertex_id_type\
>

#define CSGraphEdge CEdge<T_edge_weight_type, T_vertex_type, T_edge_data_type, T_vertex_id_type>

TEMPLATE_SPECIALIZATION
IC CSGraphEdge::CEdge(const T_edge_weight_type& weight, T_vertex_type* vertex) :
	inherited(weight, vertex)
{
}

TEMPLATE_SPECIALIZATION
IC bool CSGraphEdge::operator==(const typename CSGraphEdge::_vertex_id_type& vertex_id) const
{
	return (vertex()->vertex_id() == vertex_id);
}

TEMPLATE_SPECIALIZATION
IC bool CSGraphEdge::operator==(const CEdge& obj) const
{
	if (weight() != obj.weight())
		return (false);

	return (vertex()->vertex_id() == obj.vertex()->vertex_id());
}

TEMPLATE_SPECIALIZATION
IC const T_edge_data_type&CSGraphEdge::data() const
{
	return (m_data);
}

TEMPLATE_SPECIALIZATION
IC T_edge_data_type&CSGraphEdge::data()
{
	return (m_data);
}

#undef TEMPLATE_SPECIALIZATION
#undef CSGraphEdge

////////////////////////////////////////////////////////////////////////////
// class CEdge<..., xr_empty>
////////////////////////////////////////////////////////////////////////////

#define TEMPLATE_SPECIALIZATION template <\
	typename T_edge_weight_type,\
	typename T_vertex_type,\
	typename T_vertex_id_type\
>

#define CSGraphEdge CEdge<T_edge_weight_type, T_vertex_type, xr_empty, T_vertex_id_type>

TEMPLATE_SPECIALIZATION
IC CSGraphEdge::CEdge(const T_edge_weight_type& weight, T_vertex_type* vertex) :
	inherited(weight, vertex)
{
}

TEMPLATE_SPECIALIZATION
IC bool CSGraphEdge::operator==(const typename CSGraphEdge::_vertex_id_type& vertex_id) const
{
	return (vertex()->vertex_id() == vertex_id);
}

TEMPLATE_SPECIALIZATION
IC bool CSGraphEdge::operator==(const CEdge& obj) const
{
	if (weight() != obj.weight())
		return (false);

	return (vertex()->vertex_id() == obj.vertex()->vertex_id());
}

#undef TEMPLATE_SPECIALIZATION
#undef CSGraphEdge
