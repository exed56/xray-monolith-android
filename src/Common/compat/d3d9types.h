#pragma once

// XR_MONOLITH_PORT: заглушка d3d9types.h.
//
// xrCDB и часть xrEngine (xr_object.h, device.h, RenderDeviceRender.h)
// включают d3d9types.h напрямую ради пары Win32-типов. Сам DirectX на Android
// нет и не будет — реальный рендер это OpenGL ES, — но имена нужны, чтобы
// заголовки компилировались. Определения берём из нашего платформенного слоя,
// который уже поднимает эквиваленты всех этих типов.

#include "windows.h"
