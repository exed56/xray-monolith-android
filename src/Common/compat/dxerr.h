#pragma once

// XR_MONOLITH_PORT: заглушка DirectX Error. На Android нет DirectX, код
// проверки ошибок D3D в этой сборке не используется.
#define DX_OK 0
#define DXERR_OTHER 1
#define DXERR_NOTINITIALIZED 2
#define DXERR_INVALIDARG 3
#define DXERR_OUTOFMEMORY 4
#define DXERR_NOINTERFACE 5
#define DXERR_NOTFOUND 6
#define DXERR_UNSUPPORTED 7
