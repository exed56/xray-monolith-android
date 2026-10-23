// XR_MONOLITH_PORT: модуль GL-рендера для Android.
// Источник: colleague-oxray/src/Layers/xrRenderPC_GL/xrRender_GL.cpp
// (openxray-android, рендер через OpenGL ES 3.2).

#include "stdafx.h"

#include "../xrRender/dxRenderFactory.h"
#include "../xrRender/dxUIRender.h"
#include "../xrRender/dxDebugRender.h"
#include "../xrRender/D3DUtils.h"

#include "../../Include/xrRender/xrRender.h"

namespace xray::render::RENDER_NAMESPACE
{
constexpr pcstr RENDERER_R1_MODE   = "renderer_r1";   // id 0
constexpr pcstr RENDERER_R2_MODE   = "renderer_r2";   // id 2
constexpr pcstr RENDERER_R2_5_MODE = "renderer_r2.5"; // id 3
constexpr pcstr RENDERER_R3_MODE   = "renderer_r3";   // id 4
constexpr pcstr RENDERER_R4_MODE   = "renderer_r4";   // id 5
constexpr pcstr RENDERER_RGL_MODE = "renderer_rgl";   // id 6

class RGLRendererModule final : public RendererModule
{
    xr_vector<std::pair<pcstr, int>> modes;

public:
    bool CheckCanAddMode() const
    {
        // don't duplicate
        if (!modes.empty())
        {
            return false;
        }
        return xrRender_test_hw();
    }

    const xr_vector<std::pair<pcstr, int>>& ObtainSupportedModes() override
    {
        ZoneScoped;

        if (CheckCanAddMode())
        {
#ifdef XR_PLATFORM_WINDOWS
            modes.emplace_back(RENDERER_RGL_MODE, 6);
#else
            // XR_MONOLITH_PORT: на Android единственный бэкенд — GL, поэтому
            // основной режим — renderer_rgl (именно его лаунчер пишет в
            // user.ltx). Дополнительно оставляем renderer_r2 (монолит/Anomaly
            // построен на R2) и renderer_r3 — как в openxray-android.
            modes.emplace_back(RENDERER_RGL_MODE, 6);
            modes.emplace_back(RENDERER_R2_MODE, 2);
            modes.emplace_back(RENDERER_R3_MODE, 4);
#endif
        }
        return modes;
    }

    bool CheckGameRequirements() override
    {
        // Check if shaders are available
        if (!FS.exist("$game_shaders$", RImplementation.getShaderPath()))
        {
            Log("~ No shaders found for OpenGL");
            return false;
        }
        return true;
    }

    void SetupEnv(pcstr mode) override
    {
        ZoneScoped;

        ps_r2_sun_static = false;
        ps_r2_advanced_pp = true;

        switch (strhash(mode))
        {
        case strhash(RENDERER_R1_MODE):
            ps_r2_advanced_pp = false;
            ps_r2_smapsize = 1024;
            ps_r2_ls_flags_ext.set(R2FLAGEXT_SUN_OLD, true);
            break;

        case strhash(RENDERER_R2_MODE):
            ps_r2_advanced_pp = false;
            break;

        case strhash(RENDERER_R2_5_MODE):
        case strhash(RENDERER_R3_MODE):
        case strhash(RENDERER_R4_MODE):
        case strhash(RENDERER_RGL_MODE):
            ps_r2_advanced_pp = true;
            break;
        }

#if defined(XR_PLATFORM_ANDROID) && !defined(_EDITOR)
        // XR_MONOLITH_PORT: мобильные GPU (особенно Mali) ограничены по fill
        // rate: расширенная цепочка пост-обработки (DOF, SSAO, bloom, sun
        // shafts, volumetrics) добавляет несколько fullscreen-проходов к
        // и так тяжёлому R2-пайплайну. На Android выключаем по умолчанию —
        // так же, как в openxray-android.
        ps_r2_advanced_pp = false;
#endif

        GEnv.Render = &RImplementation;
        GEnv.RenderFactory = &RenderFactoryImpl;
        GEnv.DU = &DUImpl;
        GEnv.UIRender = &UIRenderImpl;
#ifdef DEBUG
        GEnv.DRender = &DebugRenderImpl;
        rdebug_render->Register();
#endif
        xrRender_initconsole();
    }

    void ClearEnv() override
    {
        modes.clear();

        if (GEnv.Render == &RImplementation)
        {
            GEnv.Render = nullptr;
            GEnv.RenderFactory = nullptr;
            GEnv.DU = nullptr;
            GEnv.UIRender = nullptr;
            GEnv.DRender = nullptr;
#ifdef DEBUG
            rdebug_render->Unregister();
#endif
        }
    }
} static s_rgl_module;

RendererModule* GetRendererModule()
{
    return &s_rgl_module;
}
} // namespace xray::render::RENDER_NAMESPACE
