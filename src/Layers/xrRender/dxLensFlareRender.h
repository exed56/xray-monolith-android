#pragma once

#include "../../Include/xrRender/LensFlareRender.h"

// XR_MONOLITH_PORT: классы намеренно объявлены в глобальном namespace.
// В монолитном CLensFlare (src/xrEngine/xr_efflensflare.h) объявлен
// «friend class dxLensFlareRender», и только друг может обращаться к
// protected членам (vecX, vecY, vecAxis, vecDir, vecCenter, fBlend,
// m_StateBlend). В openxray класс лежал в namespace рендера.
class dxFlareRender : public IFlareRender
{
public:
    virtual void Copy(IFlareRender& _in);

    virtual void CreateShader(LPCSTR sh_name, LPCSTR tex_name);
    virtual void DestroyShader();

    // private:
public:
    xray::render::RENDER_NAMESPACE::ref_shader hShader;
};

class dxLensFlareRender : public ILensFlareRender
{
public:
    virtual void Copy(ILensFlareRender& _in);

    virtual void Render(CLensFlare& owner, BOOL bSun, BOOL bFlares, BOOL bGradient);

    virtual void OnDeviceCreate();
    virtual void OnDeviceDestroy();

private:
    xray::render::RENDER_NAMESPACE::ref_geom hGeom;
};
