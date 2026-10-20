#include "stdafx.h"

#ifdef DEBUG
ECORE_API BOOL bDebug = FALSE;

#endif

// Video
//. u32 psCurrentMode = 1024;
u32 psCurrentVidMode[2] = {0, 0};
u32 psCurrentBPP = 32;
// release version always has "mt_*" enabled
Flags32 psDeviceFlags = {
	rsFullscreen | rsDetails | mtPhysics | mtSound | mtNetwork | rsDrawStatic | rsDrawDynamic
};

// textures
int psTextureLOD = 1;

// XR_MONOLITH_PORT: см. defines.h
DeviceMode psDeviceMode =
{
    .Monitor      = 0,
    .WindowStyle  = rsWindowedBorderless,
    .Width        = 0,
    .Height       = 0,
    .RefreshRate  = 0,
    .BitsPerPixel = 32
};
