#pragma once

// XR_MONOLITH_PORT: заглушка DirectInput. На Android ввода DirectInput нет —
// работает SDL2 (src/xrEngine/xr_input.h). Заголовок нужен только для
// сборки кода, который на Windows использовал DInput.
#include <cstdint>

#define DI_OK 0
#define DIERR_OTHER 1
#define DI_MOUSE 0x8000
#define DI_KEYBOARD 0x8001
#define DI_JOYSTICK 0x8002
#define DI8_KEYS 256
#define DI8_MOUSES 5
#define DIJOFS_X 0x800
#define DIJOFS_Y 0x801
#define DIJOFS_BALLS 0x802
#define DIJOFS_RZ 0x803
#define DIJOFS_POV 0x804
#define DIDBUTTONS 0xC000
#define DIMOUSES 0x8000
#define DIGUIDS 0x8000
#define DIERR_NOERROR 0
#define DIERR_NOTACQUIRED 2
#define DIERR_INPUTLOST 3
#define DIERR_OTHER 1
#define DIERR_UNSUPPORTED 4
#define DIERR_PARAMETER 5
#define DIERR_NOTINITIALIZED 6
#define DIERR_GENERIC 7
#define DISCL_FOREGROUND 0
#define DISCL_BACKGROUND 1
#define DISCL_EXCLUSIVE 0
#define DISCL_SHARED 2
#define DIENUM_STOP 0
#define DIENUM_CONTINUE 1

struct GUID;
typedef long HRESULT;
typedef unsigned long ULONG;

// XR_MONOLITH_PORT: STDMETHODCALLTYPE — соглашение о вызове COM-методов.
// На Windows это __stdcall, здесь — пусто.
#ifndef STDMETHODCALLTYPE
#define STDMETHODCALLTYPE
#endif

struct DIDEVCAPS
{
    unsigned short wUsage, wUsagePage;
};

struct DIDEVICEOBJECTDATA
{
    DWORD dwOfs;
    DWORD dwData;
    DWORD dwFlags;
    DWORD dwTime;
    DWORD dwReportId;
};

typedef struct _DIMOUSESTATE
{
    long dx, dy, dz;
    unsigned char button[DI8_MOUSES];
} DIMOUSESTATE;

typedef struct _DIKEYBOARDSTATE
{
    unsigned char key[DI8_KEYS];
} DIKEYBOARDSTATE;

struct IUnknown;

class DirectInput8;
class DirectInputDevice8;

#define DEFINE_METHOD(name) \
    virtual HRESULT STDMETHODCALLTYPE name = 0;

class DirectInput8
{
public:
    virtual HRESULT STDMETHODCALLTYPE QueryInterface(const GUID& riid, void** ppv) = 0;
    virtual ULONG STDMETHODCALLTYPE AddRef() = 0;
    virtual ULONG STDMETHODCALLTYPE Release() = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateDevice(DWORD dwDevType, DirectInputDevice8** lplpDev, void* pUnkOuter) = 0;
};

class DirectInputDevice8
{
public:
    virtual HRESULT STDMETHODCALLTYPE QueryInterface(const GUID& riid, void** ppv) = 0;
    virtual ULONG STDMETHODCALLTYPE AddRef() = 0;
    virtual ULONG STDMETHODCALLTYPE Release() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDataFormat(LPCSTR format) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetCooperativeLevel(void* hwnd, DWORD dwFlags) = 0;
    virtual HRESULT STDMETHODCALLTYPE Acquire() = 0;
    virtual HRESULT STDMETHODCALLTYPE Unacquire() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceState(DWORD cbData, LPVOID lpdData) = 0;
    virtual HRESULT STDMETHODCALLTYPE Poll() = 0;
};
