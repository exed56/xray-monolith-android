#pragma once

// XR_MONOLITH_PORT: заглушка Windows Multimedia. Звук на Android идёт через
// OpenAL Soft, multimedia API не используется.
//
// Типы (UINT, DWORD, LPTIMECALLBACK) уже определены движком в
// src/xrCore/_types.h — свои определения давали «typedef redefinition with
// different types».
#include <cstdint>

#define MMSYSERR_NOERROR 0
#define TIMERR_NOERROR 0
#define MCI_NO_ERROR 0

#ifndef MMRESULT
typedef unsigned int MMRESULT;
#endif
