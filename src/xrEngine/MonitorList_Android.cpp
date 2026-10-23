////////////////////////////////////////////////////////////////////////////
//	Module 		: MonitorList_Android.cpp
//  Created 	: 21.10.2026
//  Modified 	: 21.10.2026
//  Author		: XR_MONOLITH_PORT
//	Description : Список мониторов для Android (один экран)
////////////////////////////////////////////////////////////////////////////

// XR_MONOLITH_PORT: MonitorList.cpp перечисляет мониторы Windows через
// EnumDisplayMonitors/Device Setup API — на Android этого нет, а телефон
// всегда с одним экраном. Здесь заглушка: единственный «монитор» — Auto.

#include "stdafx.h"

#include "./device.h"
#include "./MonitorList.h"
#include "./xr_input.h"

ENGINE_API xr_string vid_monitor_name = "Auto";
ENGINE_API volatile long g_monitor_list_dirty = 0;

void fill_vid_monitor_list()
{
    // XR_MONOLITH_PORT: на Android монитор всегда один (Auto).
    if (!vid_monitor_token.empty())
        return;
}

void refresh_vid_monitor_list()
{
    // XR_MONOLITH_PORT: список мониторов на Android не меняется.
}

// XR_MONOLITH_PORT: смены монитора на Android нет (один экран).
bool CRenderDevice::ChangeOutputMonitor(HMONITOR /*hTargetMon*/)
{
    return false;
}

HMONITOR ResolveSelectedMonitor()
{
    // XR_MONOLITH_PORT: на Android монитор всегда один (Auto).
    return NULL;
}

void free_vid_monitor_list()
{
    // XR_MONOLITH_PORT: список мониторов на Android не меняется.
}
