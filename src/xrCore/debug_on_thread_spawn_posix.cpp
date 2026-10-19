// XR_MONOLITH_PORT: заглушка debug_on_thread_spawn().
//
// На Windows она живёт в xrDebugNew.cpp (исключён из Android-сборки: там
// sal.h/dxerr.h/direct.h). Функция вызывается из _math.cpp при создании
// каждого потока и на Windows навешивает SEH-обработчик. На POSIX обработчик
// необработанных исключений ставится один раз в xr_terminate, здесь ничего
// делать не нужно.

#include "stdafx.h"
#pragma hdrstop

#if defined(XR_PLATFORM_POSIX)
void debug_on_thread_spawn()
{
}
#endif
