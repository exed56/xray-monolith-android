#pragma once

// XR_MONOLITH_PORT: sse2neon 4.8 больше не поставляет обёртки x86intrin
// (xmmintrin.h/emmintrin.h/...), но движок продолжает их включать — весь
// xrCDB/OPCODE написан на SSE-примитивах. На Android эти примитивы
// реализуются через NEON, и sse2neon.h даёт ровно тот же набор _mm_*.
//
// На x86 настоящие заголовки из Clang не перекрываются: этот каталог
// добавляется в -I только на Android.

#include "../../../Externals/sse2neon/sse2neon.h"
