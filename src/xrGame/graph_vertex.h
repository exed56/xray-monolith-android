////////////////////////////////////////////////////////////////////////////
//	Module 		: CVertex.h
//	Created 	: 14.01.2004
//  Modified 	: 19.02.2005
//	Author		: Dmitriy Iassenev
//	Description : Graph vertex base class template
////////////////////////////////////////////////////////////////////////////

#pragma once

#include "../Common/object_broker.h"

// XR_MONOLITH_PORT: параметры шаблона переименованы в T_* (см. graph_edge.h).
template <
	typename T_data_type,
	typename T_vertex_id_type,
	typename T_graph_type
>
class CVertex
{
public:
	typedef T_vertex_id_type _vertex_id_type;
	typedef typename T_graph_type::CEdge _edge_type;
	typedef typename _edge_type::_edge_weight_type _edge_weight_type;
	typedef xr_vector<_edge_type> EDGES;
	typedef xr_vector<CVertex*> VERTICES;

private:
	T_vertex_id_type m_vertex_id;
	EDGES m_edges;
	T_data_type m_data;
	// this container holds vertices, which has edges to us
	// this is needed for the fast vertex removal
	VERTICES m_vertices;
	// this counter is use for fast edge count computation in graph
	size_t* m_edge_count;

public:
	IC CVertex(const T_data_type& data, const T_vertex_id_type& vertex_id, size_t* edge_count);
	IC ~CVertex();
	IC bool operator==(const CVertex& obj) const;
	IC void add_edge(CVertex* vertex, const _edge_weight_type& edge_weight);
	IC void remove_edge(const T_vertex_id_type& vertex_id);
	IC void on_edge_addition(CVertex* vertex);
	IC void on_edge_removal(const CVertex* vertex);
	IC const T_vertex_id_type& vertex_id() const;
	IC const T_data_type& data() const;
	IC T_data_type& data();
	IC void data(const T_data_type& data);
	IC const EDGES& edges() const;
	IC const _edge_type* edge(const T_vertex_id_type& vertex_id) const;
	IC _edge_type* edge(const T_vertex_id_type& vertex_id);
};

#include "graph_vertex_inline.h"
