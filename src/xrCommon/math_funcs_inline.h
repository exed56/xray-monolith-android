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

#include "xrCore/math_constants.h"
#include "../xrCore/_bitwise.h" // iFloor
#include "../xrCore/vector.h"    // _abs, fis_zero, fsimilar, clamp, snapto
#include "../xrCore/_std_extensions.h"

// XR_MONOLITH_PORT: deg2rad/rad2deg в монолите объявлены макросами в
// xrCore/vector.h — здесь только перегрузки для double.
#ifndef deg2rad
inline float deg2rad(float val)
{
	return val * static_cast<float>(M_PI) / 180.f;
}
inline double deg2rad(double val)
{
	return val * M_PI / 180.0;
}
#endif

#ifndef rad2deg
inline float rad2deg(float val)
{
	return val * 180.f / static_cast<float>(M_PI);
}
inline double rad2deg(double val)
{
	return val * 180.0 / M_PI;
}
#endif
