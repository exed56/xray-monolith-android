#pragma once

// XR_MONOLITH_PORT: заголовок математических помощников.
//
// В openxray это xrCommon/math_funcs_inline.h — набор inline-функций
// (fis_zero, deg2rad, clamp, snapto и т.д.). В монолите те же функции
// объявлены в xrCore/vector.h, но с другими сигнатурами (без noexcept) и
// другими типами возврата, поэтому объявление повторно давало:
//   «functions that differ only in their return type cannot be overloaded»
//   «exception specification in declaration does not match previous declaration».
//
// Поэтому здесь только те функции, которых в монолите нет, а остальное
// берётся из xrCore/vector.h.

#include <math.h>

#include "../xrCore/math_constants.h"
#include "../xrCore/_bitwise.h" // iFloor
#include "../xrCore/vector.h"    // _abs, fis_zero, fsimilar, clamp, snapto
#include "../xrCore/_std_extensions.h"

// XR_MONOLITH_PORT: deg2rad/rad2deg в монолите объявлены в
// xrCore/vector.h — здесь они были объявлены повторно, что давало
// «redefinition of 'deg2rad'».
