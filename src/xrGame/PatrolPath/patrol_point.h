////////////////////////////////////////////////////////////////////////////
//	Module 		: patrol_point.h
//	Created 	: 15.06.2004
//  Modified 	: 15.06.2004
//	Author		: Dmitriy Iassenev
//	Description : Patrol point
////////////////////////////////////////////////////////////////////////////

#pragma once

class CPatrolPath;
class CLevelGraph;
class CGameLevelCrossTable;
class CGameGraph;

#include "../../Common/object_interfaces.h"
#include "../game_graph_space.h"

// XR_MONOLITH_PORT: в монолите базовый класс — IPureSerializeObject<IReader,
// IWriter> (его проверяют object_saver/object_loader).
class XRAICORE_API CPatrolPoint : public IPureSerializeObject<IReader, IWriter>
{
protected:
    shared_str m_name;
    Fvector m_position;
    u32 m_flags;
    u32 m_level_vertex_id;
    GameGraph::_GRAPH_ID m_game_vertex_id;
    // XR_MONOLITH_PORT: признак приблизительности позиции (из монолита).
    bool m_approximate = false;

protected:
#ifdef DEBUG
    bool m_initialized;
    const CPatrolPath* m_path;
#endif

private:
    IC void correct_position(
        const CLevelGraph* level_graph, const CGameLevelCrossTable* cross, const CGameGraph* game_graph);
#ifdef DEBUG
    void verify_vertex_id(
        const CLevelGraph* level_graph, const CGameLevelCrossTable* cross, const CGameGraph* game_graph) const;
#endif

public:
    CPatrolPoint(const CLevelGraph* level_graph, const CGameLevelCrossTable* cross, const CGameGraph* game_graph,
        const CPatrolPath* path, const Fvector& position, u32 level_vertex_id, u32 flags, shared_str name);
    CPatrolPoint(const CPatrolPath* path = 0);
    inline bool operator==(const CPatrolPoint& rhs) const;
    virtual void load(IReader& stream);
    virtual void save(IWriter& stream);
    CPatrolPoint& load_raw(const CLevelGraph* level_graph, const CGameLevelCrossTable* cross,
        const CGameGraph* game_graph, IReader& stream);
    // XR_MONOLITH_PORT: методы из монолита (в openxray их нет) — нужны
    // загрузке путей из конфигов и привязке к AI-карте.
    // level != nullptr makes level_vertex_id / game_vertex_id optional: missing ids are approximated on that level.
    // false = reason, the point is unusable.
    bool load_from_config(const CInifile* ini_paths, LPCSTR patrol_name, LPCSTR point_name,
        const CGameGraph* game_graph, const GameGraph::SLevel* level, string256& reason);
    bool resolve(const CLevelGraph* level_graph, const CGameLevelCrossTable* cross, const CGameGraph* game_graph);
    void relocate(const CGameGraph& graph, GameGraph::_GRAPH_ID vertex_id, bool approximate);
    void set_lvid_from_position(const CLevelGraph* level_graph);
    IC const Fvector& position() const;
    IC const u32& level_vertex_id(
        const CLevelGraph* level_graph, const CGameLevelCrossTable* cross, const CGameGraph* game_graph) const;
    IC const GameGraph::_GRAPH_ID& game_vertex_id(
        const CLevelGraph* level_graph, const CGameLevelCrossTable* cross, const CGameGraph* game_graph) const;
    IC const u32& flags() const;
    IC const shared_str& name() const;
    // for xrGame
    const u32& level_vertex_id() const;
    // for xrGame
    const GameGraph::_GRAPH_ID& game_vertex_id() const;

#ifdef DEBUG
public:
    IC void path(const CPatrolPath* path);
#endif
};

#include "../patrol_point_inline.h"
