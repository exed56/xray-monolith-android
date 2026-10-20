#pragma once

#include "../xrCore/_vector.h"

struct xr_token;

// XR_MONOLITH_PORT: тип приведён к определению в Device_mode.cpp —
// vid_monitor_token это вектор токенов.
ENGINE_API extern xr_vector<xr_token> vid_monitor_token;

// XR_MONOLITH_PORT: тип приведён к определению в Device_mode.cpp —
// это карта «монитор → список режимов».
ENGINE_API extern xr_map<u32, xr_vector<xr_token>> vid_mode_token;
ENGINE_API extern xr_string  vid_monitor_name;

ENGINE_API void     fill_vid_monitor_list();
ENGINE_API void     free_vid_monitor_list();
ENGINE_API void     refresh_vid_monitor_list();
ENGINE_API HMONITOR ResolveSelectedMonitor();

ENGINE_API extern volatile long g_monitor_list_dirty;

ENGINE_API HMONITOR GetStartupMonitor();
ENGINE_API void     SetStartupMonitor(HMONITOR h);
ENGINE_API void     ResetStartupMonitor();
