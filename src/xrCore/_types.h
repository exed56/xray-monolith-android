#ifndef TYPES_H
#define TYPES_H

// XR_MONOLITH_PORT: XRCORE_API определяется в xrCore.h, но заголовки
// xrCore подключаются и по отдельности.
#ifndef XRCORE_API
#define XRCORE_API
#endif

// XR_MONOLITH_PORT: type_max/type_min и подобные макросы используют
// std::numeric_limits — нужен <limits>.
#include <limits>

// Type defs
typedef signed char s8;
typedef unsigned char u8;

typedef signed short s16;
typedef unsigned short u16;

typedef signed int s32;
typedef unsigned int u32;

#if defined(_MSC_VER)
typedef signed s64 s64;
typedef unsigned s64 u64;
#else
typedef signed long long s64;
typedef unsigned long long u64;
#endif

typedef float f32;
typedef double f64;

typedef char* pstr;
typedef const char* pcstr;
typedef const char* const cpcstr; // XR_MONOLITH_PORT (openxray-стиль)

struct xr_empty {};

// windoze stuff
// XR_MONOLITH_PORT: типы Windows нужны и на POSIX (LPCSTR/LPSTR/BOOL
// используются по всему движку), поэтому условие упрощено.
#if !defined(_WINDOWS_)
typedef int BOOL;
typedef pstr LPSTR;
typedef pcstr LPCSTR;
#define TRUE true
#define FALSE false
#endif

// Type limits
// XR_MONOLITH_PORT: макросы заменены шаблонными функциями. Форма
// «type_max<u8>» (как в openxray) макросом не поддерживается: макрос с
// аргументом срабатывает только при вызове «type_max<...>».
// XR_MONOLITH_PORT: это переменные-шаблоны, как в openxray
// (src/xrCore/xr_types.h). Раньше здесь были макросы, из-за чего форма
// «type_max<u8>» (без скобок) не работала.
template <class T>
constexpr T type_max = std::numeric_limits<T>::max();

template <class T>
constexpr T type_min = -std::numeric_limits<T>::max();

template <class T>
constexpr T type_zero = std::numeric_limits<T>::min();

template <class T>
constexpr T type_epsilon = std::numeric_limits<T>::epsilon();

#define int_max type_max<int>
#define int_min type_min<int>
#define int_zero type_zero<int>

#define flt_max type_max<float>
#define flt_min type_min<float>
//#define FLT_MAX 3.402823466e+38F /* max value */
//#define FLT_MIN 1.175494351e-38F /* min positive value */
#define FLT_MAX flt_max
#define FLT_MIN flt_min

#define flt_zero type_zero<float>
#define flt_eps type_epsilon<float>

#define dbl_max type_max<double>
#define dbl_min type_min<double>
#define dbl_zero type_zero<double>
#define dbl_eps type_epsilon<double>

typedef char string16[16];
typedef char string32[32];
typedef char string64[64];
typedef char string128[128];
typedef char string256[256];
typedef char string512[512];
typedef char string1024[1024];
typedef char string2048[2048];
typedef char string4096[4096];

// POSIX не даёт _MAX_PATH из windows.h — берём PATH_MAX (объявляем ДО использования)
#include <climits>
#ifndef _MAX_PATH
#define _MAX_PATH PATH_MAX
#endif

typedef char string_path[2 * _MAX_PATH];

#endif
