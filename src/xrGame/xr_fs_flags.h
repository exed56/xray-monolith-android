#pragma once

// XR_MONOLITH_PORT: в openxray у CLocatorAPI нет флага flPrintLTX
// (в монолите это бит 10 в CLocatorAPI::m_Flags, см. xray-monolith
// src/xrCore/LocatorAPI.h). Здесь определён тот же бит, чтобы команда
// консоли "log_missing_ini" и её чтение в игровом коде использовали одно
// и то же значение.
//
// Правильное решение — добавить в перечисление флагов
// src/xrCore/LocatorAPI.h строку `flPrintLTX = (1 << 10),` (как в монолите),
// после чего от этой обёртки можно отказаться.
#ifndef FS_FL_PRINT_LTX
#define FS_FL_PRINT_LTX (1 << 10)
#endif
