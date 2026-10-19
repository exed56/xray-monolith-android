#pragma once

// XR_MONOLITH_PORT: заглушка initguid.h. Определения GUID на Windows
// генерируются компилятором; на других платформах не нужны.
#define INITGUID
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8)
