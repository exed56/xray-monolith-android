// Portal.h: interface for the CPortal class.
//
//////////////////////////////////////////////////////////////////////

#pragma once
#include "../../xrCore/_fbox2.h"
#include "../../xrCore/_std_extensions.h"

namespace xray::render::RENDER_NAMESPACE
{
class CPortal;
class CSector;

struct _scissor : public Fbox2
{
    float depth;
};

// Connector
class CPortal : public IRender_Portal
#ifdef DEBUG
                ,
                public pureRender
#endif
{
public:
    using Poly = svector<Fvector, 6>;
    struct level_portal_data_t
    {
        u16 sector_front;
        u16 sector_back;
        Poly vertices;
    };

private:
    Poly poly;
    CSector *pFace, *pBack;

public:
    Fplane P;
    Fsphere S;
    u32 marker;
    BOOL bDualRender;

    void setup(const level_portal_data_t& data, const xr_vector<CSector*>& portals);

    Poly& getPoly() { return poly; }
    CSector* Back() { return pBack; }
    CSector* Front() { return pFace; }
    CSector* getSector(CSector* pFrom) { return pFrom == pFace ? pBack : pFace; }
    CSector* getSectorFacing(const Fvector& V)
    {
        if (P.classify(V) > 0)
            return pFace;
        else
            return pBack;
    }
    CSector* getSectorBack(const Fvector& V)
    {
        if (P.classify(V) > 0)
            return pBack;
        else
            return pFace;
    }
    float distance(const Fvector& V) { return _abs(P.classify(V)); }
    CPortal();
    virtual ~CPortal();

#ifdef DEBUG
    virtual void OnRender();
#endif
};

class dxRender_Visual;

// Main 'Sector' class
class CSector : public IRender_Sector
{
public:
    struct level_sector_data_t
    {
        xr_vector<u32> portals_id;
        u32 root_id;
    };

protected:
    dxRender_Visual* m_root; // whole geometry of that sector

    // Level streaming (Android): entire level geometry lives in shared vertex
    // pools, so per-sector streaming cannot move vertex data around. Instead a
    // sector is "streamed in" while its static geometry participates in the
    // draw; sectors outside the streaming radius are skipped in
    // R_dsgraph_structure::build_subspace, and their textures stop being marked
    // as visible, so CTextureStreamer can reclaim their GPU memory.
    bool m_streamed_in;
    Fvector m_center; // sector bounds used for streaming distance checks
    float m_radius;

public:
    xr_vector<CPortal*> m_portals;
    xr_vector<CFrustum> r_frustums;
    xr_vector<_scissor> r_scissors;
    _scissor r_scissor_merged;
    u32 r_marker;

public:
    // Main interface
    dxRender_Visual* root() { return m_root; }
    void setup(const level_sector_data_t& data, const xr_vector<CPortal*>& portals);

    // Level streaming
    void SetStreamedIn(bool value) { m_streamed_in = value; }
    bool IsStreamedIn() const { return m_streamed_in; }
    //! Distance to the sector bounds; negative when the point is inside them.
    float DistanceTo(const Fvector& p) const;

    CSector() : m_root(nullptr), m_streamed_in(true)
    {
        m_center.set(0, 0, 0);
        m_radius = 0;
    }
    virtual ~CSector() = default;
};

class CPortalTraverser
{
public:
    enum
    {
        VQ_HOM = (1 << 0),
        VQ_SSA = (1 << 1),
        VQ_SCISSOR = (1 << 2),
        VQ_FADE = (1 << 3), // requires SSA to work
    };

public:
    u32 i_marker; // input
    u32 i_options; // input:	culling options
    Fvector i_vBase; // input:	"view" point
    Fmatrix i_mXFORM; // input:	4x4 xform
    Fmatrix i_mXFORM_01; //
    CSector* i_start; // input:	starting point
    xr_vector<CSector*> r_sectors; // result
    xr_vector<std::pair<CPortal*, float>> f_portals; //

public:
    CPortalTraverser();
    void traverse(IRender_Sector* start, CFrustum& F, Fvector& vBase, Fmatrix& mXFORM, u32 options);
    void traverse_sector(CSector *sector, CFrustum& F, _scissor& R);
    void fade_portal(CPortal* _p, float ssa);
    void fade_render();
#ifdef DEBUG
    void dbg_draw();
#endif
};
} // namespace xray::render::RENDER_NAMESPACE
