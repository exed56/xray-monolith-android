#include "../../xrCore/stdafx.h"

#include "dxFontRender.h"

#include "../../xrEngine/GameFont.h"
#include "../../xrCore/_types.h"

using namespace xray::render::RENDER_NAMESPACE;

extern ENGINE_API BOOL g_bRendering;
extern ENGINE_API Fvector2 g_current_font_scale;

dxFontRender::~dxFontRender()
{
    pShader.destroy();
    pGeom.destroy();
}

void dxFontRender::Initialize(cpcstr cShader, cpcstr cTexture)
{
    pShader.create(cShader, cTexture);
    pGeom.create(FVF::F_TL, RImplementation.Vertex.Buffer(), RImplementation.QuadIB);
}

void dxFontRender::OnRender(CGameFont& owner)
{
    VERIFY(g_bRendering);
    if (pShader)
        RCache.set_Shader(pShader);

    if (!(owner.uFlags & CGameFont::fsValid))
    {
        R_ASSERT(pShader);
        R_constant* C = RCache.get_c(c_sbase)._get(); // get sampler
        CTexture* T = RCache.get_ActiveTexture(C ? C->samp.index : 0);
        R_ASSERT(T);
        owner.vTS.set((int)T->get_Width(), (int)T->get_Height());
        owner.fTCHeight = owner.fHeight / float(owner.vTS.y);
        owner.uFlags |= CGameFont::fsValid;
    }

    for (u32 i = 0; i < owner.strings.size();)
    {
        // calculate first-fit
        int count = 1;

        u32 length = owner.smart_strlen(owner.strings[i].string);

        while ((i + count) < owner.strings.size())
        {
            u32 L = owner.smart_strlen(owner.strings[i + count].string);

            if ((L + length) < MAX_MB_CHARS)
            {
                count++;
                length += L;
            }
            else
                break;
        }

        // lock AGP memory
        u32 vOffset;
        FVF::TL* v = (FVF::TL*)RImplementation.Vertex.Lock(length * 4, pGeom.stride(), vOffset);
        FVF::TL* start = v;

        // fill vertices
        u32 last = i + count;
        for (; i < last; i++)
        {
            CGameFont::String& PS = owner.strings[i];
            wide_char wsStr[MAX_MB_CHARS];

            const u16 len = owner.IsMultibyte() ? mbhMulti2Wide(wsStr, nullptr, MAX_MB_CHARS, PS.string) :
                                                  xr_strlen(PS.string);

            if (len)
            {
                float X = float(iFloor(PS.x));
                float Y = float(iFloor(PS.y));
                float S = PS.height * g_current_font_scale.y;
                float Y2 = Y + S;
                float fSize = 0;

                // XR_MONOLITH_PORT: в openxray здесь был поправочный коэффициент
                // для «action mark»-ов (GAME_ACTION_MARK) — в монолите такой
                // механики нет.
                const float hs = fis_zero(owner.fHeight) ? 1.0f : (PS.height / owner.fHeight);

                if (PS.align)
                {
                    fSize = owner.IsMultibyte() ? owner.SizeOf_(wsStr) : owner.SizeOf_(PS.string);
                    if (!fis_zero(owner.GetHeight()))
                        fSize *= PS.height / owner.GetHeight();
                }

                switch (PS.align)
                {
                case CGameFont::alCenter: X -= (iFloor(fSize * 0.5f)) * g_current_font_scale.x; break;
                case CGameFont::alRight: X -= iFloor(fSize); break;
                }

                const u32 clr = PS.c;
                u32 clr2 = PS.c;

                if (owner.uFlags & CGameFont::fsGradient)
                {
                    const u32 r = color_get_R(clr) / 2;
                    const u32 g = color_get_G(clr) / 2;
                    const u32 b = color_get_B(clr) / 2;
                    const u32 a = color_get_A(clr);
                    clr2 = color_rgba(r, g, b, a);
                }

#ifndef USE_DX9 // Vertex shader will cancel a DX9 correction, so make fake offset
                X -= 0.5f;
                Y -= 0.5f;
                Y2 -= 0.5f;
#endif // !USE_DX9

                for (u16 j = 0; j < len; j++)
                {
                    // XR_MONOLITH_PORT: в openxray здесь была обработка
                    // action mark-ов (GAME_ACTION_MARK/EGameActions) — в
                    // монолите их нет, рисуем символ как есть.
                    const Fvector l =
                        owner.IsMultibyte() ? owner.GetCharTC(wsStr[1 + j]) : owner.GetCharTC((u16)(u8)PS.string[j]);

                    float scw = l.z * hs * g_current_font_scale.x;

                    float fTCWidth = l.z / owner.vTS.x;

                    if (!fis_zero(l.z))
                    {
                        float tu = (l.x / owner.vTS.x);
                        float tv = (l.y / owner.vTS.y);

                        v->set(X, Y2, clr2, tu, tv + owner.fTCHeight);
                        v++;
                        v->set(X, Y, clr, tu, tv);
                        v++;
                        v->set(X + scw, Y2, clr2, tu + fTCWidth, tv + owner.fTCHeight);
                        v++;
                        v->set(X + scw, Y, clr, tu + fTCWidth, tv);
                        v++;
                    }
                    X += scw * owner.vInterval.x;
                    if (owner.IsMultibyte())
                    {
                        X -= 2;
                        if (IsNeedSpaceCharacter(wsStr[1 + j]))
                            X += owner.fXStep;
                    }
                }
            }
        }

        // Unlock and draw
        u32 vCount = (u32)(v - start);
        RImplementation.Vertex.Unlock(vCount, pGeom.stride());
        if (vCount)
        {
            RCache.set_Geometry(pGeom);
            RCache.Render(D3DPT_TRIANGLELIST, vOffset, 0, vCount, 0, vCount / 2);
        }
    }
}
