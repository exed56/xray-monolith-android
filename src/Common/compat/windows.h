#pragma once

// XR_MONOLITH_PORT: заглушка <windows.h> для Android.
//
// Движок X-Ray написан под Win32 и очень часто включает <windows.h> напрямую
// (в ядре, в слоях рендера, в физике, в UI). На Android такого заголовка нет,
// а переписывать тысячи включений — нереально.
//
// Поэтому на Android подставляется этот файл: он тянет xrCore_platform.h,
// который через Platform.hpp -> PlatformLinux.inl поднимает весь нужный набор
// типов Win32 (DWORD, HANDLE, LPSTR, CRITICAL_SECTION, SRWLOCK, LARGE_INTEGER,
// HRESULT, _alloca, __try через #ifdef и т.д.).
//
// Файл попадает в -I ТОЛЬКО для Android. На Windows настоящий windows.h из
// SDK имеет приоритет и этот каталог не добавляется вовсе.

#include "../../xrCore/xrCore_platform.h"
