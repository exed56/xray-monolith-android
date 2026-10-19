#pragma hdrstop

// XR_MONOLITH_PORT: оригинал включал <dsound.h> и определял GUID-ы DirectSound.
// Звук в monolith идёт через OpenAL (src/3rd party/OpenAL-new), DirectSound на
// Android не существует, а эти GUID-ы нужны были только для инициализации
// COM-объектов DirectSound. Поэтому на не-Windows файл пустой.
#if defined(XR_PLATFORM_WINDOWS)
#define INITGUID
#include <dsound.h>
#endif
