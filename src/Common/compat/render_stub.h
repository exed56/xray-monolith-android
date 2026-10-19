#pragma once

// XR_MONOLITH_PORT: заглушка RImplementation.
//
// RImplementation — это глобальный объект D3D-рендера (xrEngine/Render.h),
// хранящий набор настроек рендера. Общий слой xrRender обращается к нему за
// флагами (RImplementation.o.ssfx_taa, RImplementation.o.dx11_hdr10 и т.п.).
//
// На Android настоящего D3D-рендера нет: его заменяет GLES-бэкенд. Пока
// бэкенд не написан, объявляем структуру с теми же полями и значениями по
// умолчанию, чтобы общий слой собирался и не падал. Флаги затем переключит
// GLES-бэкенд.

struct RImplementationStub
{
    struct
    {
        float ssfx_taa;
        int dx11_hdr10;
        int hdr10_enabled;
        int ssfx_bloom_use_presets;
        int r2_heatvision;
        float r2_sun_lumscale;
        u32 r2_sun_lumscale_color;
    } o;
};

inline RImplementationStub& get_RImplementation_stub()
{
    static RImplementationStub instance;
    return instance;
}

#define RImplementation get_RImplementation_stub()
