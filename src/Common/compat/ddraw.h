#pragma once

// XR_MONOLITH_PORT: заглушка DirectDraw. Не используется на Android.
#include <cstdint>

#define DDERR_OTHER 1
#define DDSCL_FULLSCREEN 1
#define DDSCL_NORMAL 0

struct IDirectDraw;
struct IDirectDrawSurface;
struct IDirectDrawSurface7;
