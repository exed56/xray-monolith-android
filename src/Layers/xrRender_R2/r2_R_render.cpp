#include "stdafx.h"

#include "xrCore/Threading/TaskManager.hpp"

#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/CustomHUD.h"
#include "xrEngine/xr_object.h"

#include "Layers/xrRender/FBasicVisual.h"

namespace xray::render::RENDER_NAMESPACE
{
void CRender::RenderMenu()
{
#if defined(USE_DX11)
    TracyD3D11Zone(HW.profiler_ctx, "render_menu");
#endif
    PIX_EVENT(render_menu);
    //	Globals
    RCache.set_CullMode(CULL_CCW);
    RCache.set_Stencil(FALSE);
    RCache.set_ColorWriteEnable();

    // Main Render
    {
        Target->u_setrt(RCache, Target->rt_Generic_0, nullptr, nullptr, Target->rt_Base_Depth); // LDR RT
#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
        // iOS: rt_Generic_0 is deliberately left uncleared on desktop so the frozen scene
        // shows behind the pause menu, and the menu's opaque background repaints the text
        // area every frame anyway. On iOS the menu background video texture never creates
        // (ES formats) and the 19.5:9 drawable exceeds the area the menu art repaints, so
        // each frame's UI text piles up on the previous frame's in this RT (the shniaga
        // wheel animates text positions -> visible stacking). Clear it: menus composite on
        // black. iOS-only cost: the in-game pause menu backdrop is black instead of the
        // frozen scene.
        RCache.ClearRT(Target->rt_Generic_0, color_rgba(0, 0, 0, 255));
#endif
        g_pGamePersistent->OnRenderPPUI_main(); // PP-UI
    }
    // Distort
    {
        Target->u_setrt(RCache, Target->rt_Generic_1, nullptr, nullptr, Target->rt_Base_Depth); // Now RT is a distortion mask
        RCache.ClearRT(Target->rt_Generic_1, color_rgba(127, 127, 0, 127));
        g_pGamePersistent->OnRenderPPUI_PP(); // PP-UI
    }

    // Actual Display
    Target->u_setrt(RCache, Device.dwWidth, Device.dwHeight, Target->get_base_rt(), 0, 0, Target->get_base_zb());
    RCache.set_Shader(Target->s_menu);
    RCache.set_Geometry(Target->g_menu);

    Fvector2 p0, p1;
    u32 Offset;
    u32 C = color_rgba(255, 255, 255, 255);
    float _w = float(Device.dwWidth);
    float _h = float(Device.dwHeight);
    float d_Z = EPS_S;
    float d_W = 1.f;
    p0.set(.5f / _w, .5f / _h);
    p1.set((_w + .5f) / _w, (_h + .5f) / _h);

    FVF::TL* pv = (FVF::TL*)RImplementation.Vertex.Lock(4, Target->g_menu->vb_stride, Offset);
#if defined(USE_DX11)
    pv->set(EPS, float(_h + EPS), d_Z, d_W, C, p0.x, p1.y);
    pv++;
    pv->set(EPS, EPS, d_Z, d_W, C, p0.x, p0.y);
    pv++;
    pv->set(float(_w + EPS), float(_h + EPS), d_Z, d_W, C, p1.x, p1.y);
    pv++;
    pv->set(float(_w + EPS), EPS, d_Z, d_W, C, p1.x, p0.y);
    pv++;
#elif defined(USE_OGL)
    pv->set(EPS, EPS, d_Z, d_W, C, p0.x, p0.y);
    pv++;
    pv->set(EPS, float(_h + EPS), d_Z, d_W, C, p0.x, p1.y);
    pv++;
    pv->set(float(_w + EPS), EPS, d_Z, d_W, C, p1.x, p0.y);
    pv++;
    pv->set(float(_w + EPS), float(_h + EPS), d_Z, d_W, C, p1.x, p1.y);
    pv++;
#else
#   error No graphics API selected or enabled!
#endif
    RImplementation.Vertex.Unlock(4, Target->g_menu->vb_stride);
    RCache.Render(D3DPT_TRIANGLELIST, Offset, 0, 4, 0, 2);
}

extern u32 g_r;
void CRender::Render()
{
    ZoneScoped;
#if defined(USE_DX11)
    TracyD3DZone(HW.profiler_ctx, "Render");
#endif
    PIX_EVENT(CRender_Render);

#if defined(XR_PLATFORM_ANDROID)
    // Release-build render-phase timers (the BasicStats ones are DEBUG-only).
    struct RpScope
    {
        u64& acc;
        u64 t0;
        RpScope(u64& a) : acc(a) { t0 = CPU::QPC() * 1000000ull / (CPU::qpc_freq ? CPU::qpc_freq : 1); }
        ~RpScope() { acc += CPU::QPC() * 1000000ull / (CPU::qpc_freq ? CPU::qpc_freq : 1) - t0; }
    };
    static u64 s_rpGraphUs = 0, s_rpDetailsUs = 0, s_rpTotalUs = 0;
    static u64 s_rpLightsUs = 0, s_rpCombineUs = 0, s_rpMiscUs = 0;
    static u64 s_rpSyncUs = 0, s_rpPrepUs = 0;
    static u64 s_rpSunUs = 0, s_rpSkyUs = 0, s_rpHudUs = 0, s_rpWmUs = 0, s_rpRainUs = 0;
    static u64 s_rpWaitUs = 0, s_rpLodsUs = 0, s_rpOccqUs = 0;
    static u64 s_rpFlushOccUs = 0, s_rpLightVisUs = 0, s_rpAccumUs = 0;
    static u64 s_callsAcc = 0, s_statesAcc = 0, s_texAcc = 0;
    static u32 s_rpFrames = 0;
    RpScope rpTotal(s_rpTotalUs);
#endif

    g_r = 1;

    rmNormal(RCache);

    IMainMenu* pMainMenu = g_pGamePersistent ? g_pGamePersistent->m_pMainMenu : 0;
    bool bMenu = pMainMenu ? pMainMenu->CanSkipSceneRendering() : false;

    // XXX: do we need to handle case when there is level, but HUD isn't loaded yet?
    // if (!(g_pGameLevel && g_hud) || bMenu)
    if (!g_pGameLevel || bMenu)
    {
        Target->u_setrt(RCache, Device.dwWidth, Device.dwHeight, Target->get_base_rt(), 0, 0, Target->get_base_zb());
        return;
    }

    if (m_bFirstFrameAfterReset)
    {
        m_bFirstFrameAfterReset = false;
        return;
    }

    //.	VERIFY					(g_pGameLevel && g_pGameLevel->pHUD);
    auto& dsgraph = get_imm_context();

    //******* Z-prefill calc - DEFERRER RENDERER
    if (ps_r2_ls_flags.test(R2FLAG_ZFILL))
    {
        PIX_EVENT(DEFER_Z_FILL);
        BasicStats.Culling.Begin();
        float z_distance = ps_r2_zfill;
        Fmatrix m_zfill, m_project;
        m_project.build_projection(deg2rad(Device.fFOV /* *Device.fASPECT*/), Device.fASPECT, VIEWPORT_NEAR,
            z_distance * g_pGamePersistent->Environment().CurrentEnv.far_plane);
        m_zfill.mul(m_project, Device.mView);

        if (last_sector_id != IRender_Sector::INVALID_SECTOR_ID)
        {
            dsgraph.o.phase = PHASE_SMAP;
            dsgraph.r_pmask(true, false); // enable priority "0"
            dsgraph.set_Recorder(nullptr);
            dsgraph.o.use_hom = true;
            dsgraph.o.is_main_pass = true;
            dsgraph.o.sector_id = last_sector_id;
            dsgraph.o.portal_traverse_flags = CPortalTraverser::VQ_HOM | CPortalTraverser::VQ_SSA | CPortalTraverser::VQ_FADE;
            dsgraph.o.spatial_traverse_flags = ISpatial_DB::O_ORDERED;
            dsgraph.o.spatial_types = STYPE_RENDERABLE | STYPE_LIGHTSOURCE;
            dsgraph.o.view_pos = Device.vCameraPosition;
            dsgraph.o.xform = m_zfill;
            dsgraph.o.view_frustum = ViewBase;
            dsgraph.o.query_box_side = VIEWPORT_NEAR + EPS_L;
            dsgraph.o.precise_portals = true;

            dsgraph.build_subspace();
        }
        BasicStats.Culling.End();
    }

    //*******
    // Sync point
    BasicStats.WaitS.Begin();
    {
#if defined(XR_PLATFORM_ANDROID)
        RpScope rp(s_rpWaitUs);
#endif
        q_sync_point.Wait(ps_r2_wait_sleep, ps_r2_wait_timeout);
    }
    BasicStats.WaitS.End();
    q_sync_point.End();

#if defined(XR_PLATFORM_ANDROID)
    { RpScope rp(s_rpSyncUs); r_main.sync(); }
#else
    r_main.sync();
#endif

    if (ps_r2_ls_flags.test(R2FLAG_ZFILL))
    {
        // flush
#if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpPrepUs); Target->phase_scene_prepare(); }
#else
        Target->phase_scene_prepare();
#endif
        dsgraph.cmd_list.set_ColorWriteEnable(FALSE);
        #if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpGraphUs); dsgraph.render_graph(0); }
#else
        dsgraph.render_graph(0);
#endif
        dsgraph.cmd_list.set_ColorWriteEnable();
    }
    else
    {
#if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpPrepUs); Target->phase_scene_prepare(); }
#else
        Target->phase_scene_prepare();
#endif
    }

    BOOL split_the_scene_to_minimize_wait = FALSE;
    if (ps_r2_ls_flags.test(R2FLAG_EXP_SPLIT_SCENE))
        split_the_scene_to_minimize_wait = TRUE;

    //******* Main render :: PART-0	-- first
#ifdef USE_OGL
    if (psDeviceFlags.test(rsWireframe))
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
#endif
    if (!split_the_scene_to_minimize_wait)
    {
        PIX_EVENT(DEFER_PART0_NO_SPLIT);
        // level, DO NOT SPLIT
        Target->phase_scene_begin();
#if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpHudUs); dsgraph.render_hud(); }
#else
        dsgraph.render_hud();
#endif
        #if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpGraphUs); dsgraph.render_graph(0); }
#else
        dsgraph.render_graph(0);
#endif
#if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpLodsUs); dsgraph.render_lods(true, true); }
#else
        dsgraph.render_lods(true, true);
#endif
        if (Details)
            #if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpDetailsUs); Details->Render(dsgraph.cmd_list); }
#else
        Details->Render(dsgraph.cmd_list);
#endif
        Target->phase_scene_end();
    }
    else
    {
        PIX_EVENT(DEFER_PART0_SPLIT);
        // level, SPLIT
        Target->phase_scene_begin();
        #if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpGraphUs); dsgraph.render_graph(0); }
#else
        dsgraph.render_graph(0);
#endif
        Target->disable_aniso();
    }
#ifdef USE_OGL
    if (psDeviceFlags.test(rsWireframe))
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
#endif

    //******* Occlusion testing of volume-limited light-sources
#if defined(XR_PLATFORM_ANDROID)
    { RpScope rp(s_rpOccqUs); Target->phase_occq(); }
#else
    Target->phase_occq();
#endif
    LP_normal.clear();
    LP_pending.clear();
    if (o.msaa)
    {
#if defined(USE_DX11)
        dsgraph.cmd_list.set_ZB(Target->rt_MSAADepth->pZRT[dsgraph.cmd_list.context_id]);
#elif defined(USE_OGL)
        dsgraph.cmd_list.set_ZB(Target->rt_MSAADepth->pZRT);
#endif
    }
    {
        PIX_EVENT(DEFER_TEST_LIGHT_VIS);
        light_Package& LP = Lights.package;

        // stats
        Stats.l_shadowed = LP.v_shadowed.size();
        Stats.l_unshadowed = LP.v_point.size() + LP.v_spot.size();
        Stats.l_total = Stats.l_shadowed + Stats.l_unshadowed;

        // perform tests
        size_t count = 0;
        count = _max(count, LP.v_point.size());
        count = _max(count, LP.v_spot.size());
        count = _max(count, LP.v_shadowed.size());
#if defined(XR_PLATFORM_ANDROID)
        RpScope rpLightVis(s_rpLightVisUs);
#endif
        for (size_t it = 0; it < count; it++)
        {
            if (it < LP.v_point.size())
            {
                light* L = LP.v_point[it];
                L->vis_prepare(dsgraph.cmd_list);
                if (L->vis.pending)
                    LP_pending.v_point.push_back(L);
                else
                    LP_normal.v_point.push_back(L);
            }
            if (it < LP.v_spot.size())
            {
                light* L = LP.v_spot[it];
                L->vis_prepare(dsgraph.cmd_list);
                if (L->vis.pending)
                    LP_pending.v_spot.push_back(L);
                else
                    LP_normal.v_spot.push_back(L);
            }
            if (it < LP.v_shadowed.size())
            {
                light* L = LP.v_shadowed[it];
                L->vis_prepare(dsgraph.cmd_list);
                if (L->vis.pending)
                    LP_pending.v_shadowed.push_back(L);
                else
                    LP_normal.v_shadowed.push_back(L);
            }
        }
    }
    LP_normal.sort();
    LP_pending.sort();

    //******* Main render :: PART-1 (second)
    if (split_the_scene_to_minimize_wait)
    {
        PIX_EVENT(DEFER_PART1_SPLIT);
        // skybox can be drawn here
        if (false)
        {
            Target->u_setrt(dsgraph.cmd_list, Target->rt_Generic_0_r, Target->rt_Generic_1_r, nullptr, Target->rt_MSAADepth);
            dsgraph.cmd_list.set_CullMode(CULL_NONE);
            dsgraph.cmd_list.set_Stencil(FALSE);

            // draw skybox
            dsgraph.cmd_list.set_ColorWriteEnable();
            dsgraph.cmd_list.set_Z(false);
            { RpScope rp(s_rpSkyUs); g_pGamePersistent->Environment().RenderSky(); }
            dsgraph.cmd_list.set_Z(true);
        }

        // level
        Target->phase_scene_begin();
#if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpHudUs); dsgraph.render_hud(); }
#else
        dsgraph.render_hud();
#endif
#if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpLodsUs); dsgraph.render_lods(true, true); }
#else
        dsgraph.render_lods(true, true);
#endif
        if (Details)
            #if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpDetailsUs); Details->Render(dsgraph.cmd_list); }
#else
        Details->Render(dsgraph.cmd_list);
#endif
        Target->phase_scene_end();
    }

    if (g_pGameLevel->pHUD && g_pGameLevel->pHUD->RenderActiveItemUIQuery())
    {
        Target->phase_wallmarks();
        { RpScope rp(s_rpHudUs); dsgraph.render_hud_ui(); }
    }

    // Wall marks
    if (Wallmarks)
    {
        PIX_EVENT(DEFER_WALLMARKS);
        Target->phase_wallmarks();
        g_r = 0;
        { RpScope rp(s_rpWmUs); Wallmarks->Render(); } // wallmarks has priority as normal geometry
    }

    // Update incremental shadowmap-visibility solver
    {
        PIX_EVENT(DEFER_FLUSH_OCCLUSION);
#if defined(XR_PLATFORM_ANDROID)
        RpScope rpFlush(s_rpFlushOccUs);
#endif
        u32 it = 0;
        for (it = 0; it < Lights_LastFrame.size(); it++)
        {
            if (0 == Lights_LastFrame[it])
                continue;
            try
            {
                for (int id = 0; id < 3; ++id)
                    Lights_LastFrame[it]->svis[id].flushoccq();
            }
            catch (...)
            {
                Msg("! Failed to flush-OCCq on light [%d] %X", it, *(u32*)(&Lights_LastFrame[it]));
            }
        }
        Lights_LastFrame.clear();
    }

    // full screen pass to mark msaa-edge pixels in highest stencil bit
    if (o.msaa)
    {
        PIX_EVENT(MARK_MSAA_EDGES);
        Target->mark_msaa_edges();
    }

#if defined(XR_PLATFORM_ANDROID)
    { RpScope rp(s_rpRainUs); r_rain.sync(); }
#else
    r_rain.sync();
#endif

    // Directional light - fucking sun
    {
        PIX_EVENT(DEFER_SUN);
        Stats.l_visible++;
        if (!RImplementation.o.oldshadowcascades)
            r_sun.sync();
        else
            r_sun_old.sync();
        Target->accum_direct_blend(dsgraph.cmd_list);
    }

    {
        PIX_EVENT(DEFER_SELF_ILLUM);
#if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpAccumUs); Target->phase_accumulator(dsgraph.cmd_list); }
#else
        Target->phase_accumulator(dsgraph.cmd_list);
#endif
        // Render emissive geometry, stencil - write 0x0 at pixel pos
        dsgraph.cmd_list.set_xform_project(Device.mProject);
        dsgraph.cmd_list.set_xform_view(Device.mView);
        // Stencil - write 0x1 at pixel pos -
        if (!o.msaa)
        {
            dsgraph.cmd_list.set_Stencil(TRUE, D3DCMP_ALWAYS, 0x01, 0xff, 0xff,
                D3DSTENCILOP_KEEP, D3DSTENCILOP_REPLACE, D3DSTENCILOP_KEEP);
        }
        else
        {
            dsgraph.cmd_list.set_Stencil(TRUE, D3DCMP_ALWAYS, 0x01, 0xff, 0x7f,
                D3DSTENCILOP_KEEP, D3DSTENCILOP_REPLACE, D3DSTENCILOP_KEEP);
        }
        dsgraph.cmd_list.set_CullMode(CULL_CCW);
        dsgraph.cmd_list.set_ColorWriteEnable();
        dsgraph.render_emissive();
    }

    // Lighting, non dependant on OCCQ
    {
        PIX_EVENT(DEFER_LIGHT_NO_OCCQ);
#if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpLightsUs); render_lights(LP_normal); }
#else
        render_lights(LP_normal);
#endif
    }

    // Lighting, dependant on OCCQ
    {
        PIX_EVENT(DEFER_LIGHT_OCCQ);
#if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpLightsUs); render_lights(LP_pending); }
#else
        render_lights(LP_pending);
#endif
    }

    // Postprocess
    {
        PIX_EVENT(DEFER_LIGHT_COMBINE);
#if defined(XR_PLATFORM_ANDROID)
        { RpScope rp(s_rpCombineUs); Target->phase_combine(); }
#else
        Target->phase_combine();
#endif
    }

    VERIFY(dsgraph.mapDistort.empty());
#if defined(XR_PLATFORM_ANDROID)
    s_callsAcc += RCache.stat.render.calls;
    s_statesAcc += RCache.stat.states;
    s_texAcc += RCache.stat.textures;
    if ((++s_rpFrames % 150) == 0)
    {
        const u64 avgCalls = s_callsAcc / 150, avgStates = s_statesAcc / 150, avgTex = s_texAcc / 150;
        s_callsAcc = s_statesAcc = s_texAcc = 0;
        const double mMisc = double(s_rpMiscUs) / 1000.0 / 150.0;
        Msg("* rrender: total=%.1f graph=%.1f details=%.1f lights=%.1f combine=%.1f sky=%.1f hud=%.1f wm=%.1f wait=%.1f lods=%.1f occq=%.1f flushocc=%.1f lightvis=%.1f accum=%.1f rainsync=%.1f sync=%.1f prep=%.1f misc=%.1f rest=%.1f calls=%u states=%u tex=%u",
            double(s_rpTotalUs) / 1000.0 / 150.0,
            double(s_rpGraphUs) / 1000.0 / 150.0,
            double(s_rpDetailsUs) / 1000.0 / 150.0,
            double(s_rpLightsUs) / 1000.0 / 150.0,
            double(s_rpCombineUs) / 1000.0 / 150.0,
            double(s_rpSkyUs) / 1000.0 / 150.0,
            double(s_rpHudUs) / 1000.0 / 150.0,
            double(s_rpWmUs) / 1000.0 / 150.0,
            double(s_rpWaitUs) / 1000.0 / 150.0,
            double(s_rpLodsUs) / 1000.0 / 150.0,
            double(s_rpOccqUs) / 1000.0 / 150.0,
            double(s_rpFlushOccUs) / 1000.0 / 150.0,
            double(s_rpLightVisUs) / 1000.0 / 150.0,
            double(s_rpAccumUs) / 1000.0 / 150.0,
            double(s_rpRainUs) / 1000.0 / 150.0,
            double(s_rpSyncUs) / 1000.0 / 150.0,
            double(s_rpPrepUs) / 1000.0 / 150.0,
            mMisc,
            (double(s_rpTotalUs) - double(s_rpGraphUs) - double(s_rpDetailsUs)) / 1000.0 / 150.0,
            (u32)avgCalls, (u32)avgStates, (u32)avgTex);
        s_rpTotalUs = s_rpGraphUs = s_rpDetailsUs = s_rpLightsUs = s_rpCombineUs = 0;
        s_rpMiscUs = 0;
        s_rpSyncUs = s_rpPrepUs = 0;
        s_rpSkyUs = s_rpHudUs = s_rpWmUs = s_rpRainUs = 0;
        s_rpWaitUs = s_rpLodsUs = s_rpOccqUs = 0;
        s_rpHudUs = s_rpFlushOccUs = s_rpLightVisUs = s_rpAccumUs = s_rpRainUs = 0;
    }
#endif
}

void CRender::render_forward()
{
    ZoneScoped;
    auto& dsgraph = get_imm_context();

    //******* Main render - second order geometry (the one, that doesn't support deffering)
    //.todo: should be done inside "combine" with estimation of of luminance, tone-mapping, etc.
    {
        //	Igor: we don't want to render old lods on next frame.
        dsgraph.mapLOD.clear();
        dsgraph.render_graph(1); // normal level, secondary priority
        dsgraph.PortalTraverser.fade_render(); // faded-portals
        dsgraph.render_sorted(); // strict-sorted geoms
        g_pGamePersistent->Environment().RenderLast(); // rain/thunder-bolts
    }
}

// Перед началом рендера мира --#SM+#--
void CRender::BeforeWorldRender() {}

// После рендера мира и пост-эффектов --#SM+#--
void CRender::AfterWorldRender() {}
} // namespace xray::render::RENDER_NAMESPACE
