#pragma once

// XR_MONOLITH_PORT: заглушка process.h. Нужны _getpid и подобные.
#include <cstdint>
#include <unistd.h>

// XR_MONOLITH_PORT: только _getpid — остальные имена конфликтуют с
// одноимёнными функциями стандартной библиотеки.
inline int _getpid() { return (int)getpid(); }
