#pragma once

// XR_MONOLITH_PORT: константы математики.
//
// В openxray это отдельный заголовок с constexpr-константами (EPS_S, EPS_L,
// M_SQRT1_2, PI_MUL_2..6). В монолите те же константы объявлены в
// xrCore/vector.h — как const-переменные (внутри #if/#else веток) или как
// макросы. Повторное объявление давало «redefinition of 'EPS_S'».
//
// Поэтому здесь ничего не объявляем, а просто подключаем xrCore/vector.h —
// там есть все нужные константы.
#include "xrCore/vector.h"
