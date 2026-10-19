#pragma once

// XR_MONOLITH_PORT: d3d11_4.h на Android не существует. Все нужные константы и
// типы собраны в заглушке d3d9.h, поэтому просто переиспользуем её.
#include "d3d9.h"
