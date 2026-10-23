// XR_MONOLITH_PORT: режим игровой сборки.
//
// В openxray движок умеет запускаться на трёх оригинальных сборках
// трилогии: «Тень Чернобыля» (SoC), «Чистое небо» (CS) и «Зов Припяти» (CoP).
// Режим выбирается ключом командной строки (-soc / -cs / -cop) либо
// секцией [compatibility] game_mode в openxray.ltx.
//
// Признаки используются слоем частиц (ShadowOfChernobylMode), инициализацией
// устройства (ClearSkyMode) и шейдерами GL (USE_SHOC_RESOURCES).
//
// Движок Monolith собран под базу «Зова Припяти» (X-Ray 1.6.02 + правки CoC),
// поэтому по умолчанию включён режим CoP, а остальные режимы требуют
// соответствующей игровой логики (см. docs/GAME_BUILDS.md).

#include "stdafx.h"
#include "defines.h"
#include "../xrCore/xrCore.h"

ENGINE_API bool ShadowOfChernobylMode = false;
ENGINE_API bool ClearSkyMode = false;
ENGINE_API bool CallOfPripyatMode = true;

void set_soc_mode()
{
    ShadowOfChernobylMode = true;
    ClearSkyMode = false;
    CallOfPripyatMode = false;
}

void set_cs_mode()
{
    ShadowOfChernobylMode = false;
    ClearSkyMode = true;
    CallOfPripyatMode = false;
}

void set_cop_mode()
{
    ShadowOfChernobylMode = false;
    ClearSkyMode = false;
    CallOfPripyatMode = true;
}

void set_free_mode()
{
    ShadowOfChernobylMode = false;
    ClearSkyMode = false;
    CallOfPripyatMode = false;
}

// Выбор режима по ключам командной строки. Вызывается при инициализации
// движка, до создания устройства и загрузки конфигов.
void init_game_mode()
{
    if (strstr(Core.Params, "-shoc") || strstr(Core.Params, "-soc"))
    {
        set_soc_mode();
        return;
    }
    if (strstr(Core.Params, "-cs"))
    {
        set_cs_mode();
        return;
    }
    if (strstr(Core.Params, "-cop"))
    {
        set_cop_mode();
        return;
    }
    if (strstr(Core.Params, "-unlock_game_mode"))
    {
        set_free_mode();
        return;
    }

    // openxray.ltx: [compatibility] game_mode
    CInifile* cfg = nullptr;
    if (FS.exist("$game_config$"))
    {
        cfg = CInifile::Create("$game_config$");
    }
    if (cfg)
    {
        if (cfg->section_exist("compatibility"))
        {
            // XR_MONOLITH_PORT: в монолитном CInifile нет r_string с третьим
            // аргументом (значением по умолчанию) — читаем секцию напрямую.
            LPCSTR mode = cfg->r_string("compatibility", "game_mode");
            if (!mode)
                mode = "cop";
            if (xr_strcmpi("cs", mode) == 0)
                set_cs_mode();
            else if (xr_strcmpi("shoc", mode) == 0 || xr_strcmpi("soc", mode) == 0)
                set_soc_mode();
            else if (xr_strcmpi("unlock", mode) == 0)
                set_free_mode();
            else
                set_cop_mode();
        }
        xr_delete(cfg);
    }
}
