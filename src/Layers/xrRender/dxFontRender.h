#pragma once

#include "../../Include/xrRender/FontRender.h"

#include "../../xrEngine/GameFont.h"
#include "FVF.h"

// XR_MONOLITH_PORT: класс намеренно объявлен в глобальном namespace.
// В монолитном CGameFont (src/xrEngine/GameFont.h) объявлен
// «friend class dxFontRender», и только друг может обращаться к
// protected/private членам шрифта (vTS, fTCHeight, fHeight, GetCharTC,
// CGameFont::String). В openxray класс лежал в namespace рендера, и
// дружбы с CGameFont не было.
class dxFontRender : public IFontRender
{
public:
    dxFontRender() = default;
    ~dxFontRender() override;

    void Initialize(cpcstr cShader, cpcstr cTexture) override;
    void OnRender(CGameFont& owner) override;

private:
    inline void ImprintChar(Fvector l, const CGameFont& owner, xray::render::RENDER_NAMESPACE::FVF::TL*& v, float& X,
        float Y2, u32 clr2, float Y, u32 clr, wide_char* wsStr, int j);

private:
    xray::render::RENDER_NAMESPACE::ref_shader pShader;
    xray::render::RENDER_NAMESPACE::ref_geom pGeom;
};
