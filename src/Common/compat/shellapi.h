#pragma once

// XR_MONOLITH_PORT: заглушка Shell API. На Android используется SDL.
#include <cstdint>

#define MAX_PATH 260

typedef void* HINSTANCE;

// XR_MONOLITH_PORT: объявления убраны — имена конфликтуют с одноимёнными
// функциями стандартной библиотеки (unistd.h, unistd).
