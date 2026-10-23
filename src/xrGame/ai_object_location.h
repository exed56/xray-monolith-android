////////////////////////////////////////////////////////////////////////////
//	Module 		: ai_object_location.h
//	Created 	: 27.11.2003
//  Modified 	: 27.11.2003
//	Author		: Dmitriy Iassenev
//	Description : AI object location
////////////////////////////////////////////////////////////////////////////

#pragma once

#include "game_graph_space.h"

namespace LevelGraph
{
class CLevelVertex;
};

class CAI_ObjectLocation
{
public:
    using _GRAPH_ID = GameGraph::_GRAPH_ID;
    using CGameVertex = GameGraph::CGameVertex;
    using CLevelVertex = LevelGraph::CLevelVertex;

private:
    u32 m_level_vertex_id;
    _GRAPH_ID m_game_vertex_id;

public:
    IC CAI_ObjectLocation();
    IC void init();
    IC void reinit();
    IC void game_vertex(CGameVertex const* game_vertex);
    IC void game_vertex(_GRAPH_ID const& game_vertex_id);
    IC const CGameVertex* game_vertex() const;
    IC const _GRAPH_ID game_vertex_id() const;
    IC void level_vertex(CLevelVertex const* level_vertex);
    IC void level_vertex(u32 const& level_vertex_id);
    IC const CLevelVertex* level_vertex() const;
    IC const u32 level_vertex_id() const;
};

#include "ai_object_location_inline.h"
// XR_MONOLITH_PORT: в монолите объявления level_vertex()/game_vertex() не
// inline, и определения лежат в ai_object_location_impl.h (его подключал
// только GameObject.cpp) — поэтому символы были обычными. У нас объявления
// inline, а определения не были видны всем TU — линковщик получал undefined.
#include "ai_object_location_impl.h"
