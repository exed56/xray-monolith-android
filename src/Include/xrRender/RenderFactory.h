#ifndef RenderFactory_included
#define RenderFactory_included
#pragma once

class IWallMarkArray;

#ifdef DEBUG
class IObjectSpaceRender;
#endif // DEBUG

class IFontRender;
class IApplicationRender;
class IEnvDescriptorRender;
class IFlareRender;
class ILensFlareRender;
class IRainRender;
class IThunderboltRender;
class IEnvironmentRender;
class IStatsRender;
class IRenderDeviceRender;
class IEnvDescriptorRender;
class IThunderboltRender;
class IThunderboltDescRender;
class IRainRender;
class ILensFlareRender;
class IImGuiRender;
class IEnvironmentRender;
class IStatGraphRender;
class IFlareRender;
class IUIShader;
class IUISequenceVideoItem;

#define RENDER_FACTORY_INTERFACE(Class)\
    virtual I##Class* Create##Class() = 0;\
    virtual void Destroy##Class(I##Class* pObject) = 0;

class IRenderFactory
{
public:
#ifndef _EDITOR
    // XR_MONOLITH_PORT: статистика и «приложение» рендера нужны движку
    // (Stats.h, x_ray.h) — в openxray эти методы были закомментированы.
    RENDER_FACTORY_INTERFACE(StatsRender)
    RENDER_FACTORY_INTERFACE(ApplicationRender)
    RENDER_FACTORY_INTERFACE(UISequenceVideoItem)
    RENDER_FACTORY_INTERFACE(UIShader)
    RENDER_FACTORY_INTERFACE(StatGraphRender)
#ifdef DEBUG
    RENDER_FACTORY_INTERFACE(ObjectSpaceRender)
#endif // DEBUG
    RENDER_FACTORY_INTERFACE(WallMarkArray)
#endif // _EDITOR

#ifndef _EDITOR
    RENDER_FACTORY_INTERFACE(EnvironmentRender)
    RENDER_FACTORY_INTERFACE(EnvDescriptorRender)
    RENDER_FACTORY_INTERFACE(RainRender)
    RENDER_FACTORY_INTERFACE(LensFlareRender)
    RENDER_FACTORY_INTERFACE(ImGuiRender)
    RENDER_FACTORY_INTERFACE(ThunderboltRender)
    RENDER_FACTORY_INTERFACE(ThunderboltDescRender)
    RENDER_FACTORY_INTERFACE(FlareRender)
#endif // _EDITOR
    RENDER_FACTORY_INTERFACE(FontRender)
protected:
    // virtual IEnvDescriptorRender *CreateEnvDescriptorRender() = 0;
    // virtual void DestroyEnvDescriptorRender(IEnvDescriptorRender *pObject) = 0;
};

#endif // RenderFactory_included
