////////////////////////////////////////////////////////////////////////////
//	Module 		: Engine_Globals_stub.cpp
//  Created 	: 21.10.2026
//  Modified 	: 21.10.2026
//  Author		: XR_MONOLITH_PORT
//	Description : Определения глобальных переменных движка
////////////////////////////////////////////////////////////////////////////

// XR_MONOLITH_PORT: часть глобальных переменных движка объявлена в
// заголовках, но определена в файлах, которые на Android не собираются
// (DirectInput-ввод, отчёты об ошибках, статистика памяти). Здесь они
// определены с теми же значениями по умолчанию, что и в монолите.

#include "stdafx.h"

#include "xr_input.h"
#include "IInputReceiver.h"

// XR_MONOLITH_PORT: размеры буферов ввода (в монолите — Xr_input.cpp).
int KEYBOARDBUFFERSIZE = 128;
int MOUSEBUFFERSIZE = 128;

// чувствительность мыши (консольная переменная)
float psMouseSens = 0.5f;
float psMouseSensScale = 1.0f;
float psMouseSensVerticalK = 1.0f;
Flags32 psMouseInvert = { 0 };

