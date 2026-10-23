////////////////////////////////////////////////////////////////////////////
//	Module 		: reshade_stub.cpp
//  Created 	: 21.10.2026
//  Modified 	: 21.10.2026
//  Author		: XR_MONOLITH_PORT
//	Description : Заглушка ReShade (Windows DLL-инъекция)
////////////////////////////////////////////////////////////////////////////

// XR_MONOLITH_PORT: ReShade — это внешняя DLL, внедряемая в процесс
// (Windows). На Android такой механизм неприменим, поэтому исходники
// ReShadeCompat не собираются, а вызовы движка закрывает эта заглушка.

#include "stdafx.h"

namespace
{
    bool g_reshade_initialized = false;
} // namespace

bool init_reshade()
{
    // XR_MONOLITH_PORT: ReShade на Android не поддерживается.
    g_reshade_initialized = false;
    return false;
}

void unregister_reshade()
{
    g_reshade_initialized = false;
}

void render_reshade_effects()
{
    // заглушка: эффектов ReShade на Android нет
}
