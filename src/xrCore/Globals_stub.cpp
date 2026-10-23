////////////////////////////////////////////////////////////////////////////
//	Module 		: Globals_stub.cpp
//  Created 	: 21.10.2026
//  Modified 	: 21.10.2026
//  Author		: XR_MONOLITH_PORT
//	Description : Определения глобальных переменных xrCore
////////////////////////////////////////////////////////////////////////////

// XR_MONOLITH_PORT: xrDebugNew.cpp (свой аллокатор с отчётами об ошибках)
// на Android не собирается, но глобалы, которые он определял, используются
// в игровом коде.

#include "stdafx.h"

typedef void (*full_memory_stats_callback_type)();

// колбэк полной статистики памяти (в монолите — xrDebugNew.cpp)
XRCORE_API full_memory_stats_callback_type g_full_memory_stats_callback = 0;

// файл отчёта об ошибке (в монолите — alife_storage_manager.cpp)
XRCORE_API string_path g_bug_report_file;
