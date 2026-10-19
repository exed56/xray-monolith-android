// XR_MONOLITH_PORT: межмодульные глобалы xrParticles -> xrRender.
//
// ps_particle_update_coeff — это консольная переменная рендера
// (src/Layers/xrRender/xrRender_console.cpp:370), которую читает и
// xrParticles, и сам xrRender. На Windows это работало как импорт из
// xrRender.dll. NDK линкует .so с -Wl,--no-undefined, поэтому объявляем
// символ weak: линкер перестаёт его требовать, а подстановка происходит в
// момент загрузки из глобальной таблицы символов libxrRender_GL.so.
//
// Если бы xrRender по какой-то причине не загрузился, переменная осталась бы
// равной 1.f — это дефолт, который и заявлен в оригинале.

#include "stdafx.h"
#pragma hdrstop

#if defined(XR_PLATFORM_POSIX)

__attribute__((weak)) float ps_particle_update_coeff = 1.f;

#endif // XR_PLATFORM_POSIX