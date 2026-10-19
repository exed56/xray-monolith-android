#pragma once

// XR_MONOLITH_PORT: windowsx.h на Windows даёт макросы Win16 (WM_* обработчики
// окон). В движке используется только пара объявлений функций, которые уже
// есть в PlatformLinux.inl, поэтому здесь достаточно windows.h.
#include "windows.h"
