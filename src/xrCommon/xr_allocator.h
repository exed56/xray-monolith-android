#pragma once

// XR_MONOLITH_PORT: xr_allocator определён в src/xrCore/_stl_extensions.h.
// Здесь была вторая копия — clang ругался «redefinition of xr_allocator
// as different kind of symbol».
#include "../xrCore/_stl_extensions.h"
