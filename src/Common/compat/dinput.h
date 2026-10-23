#pragma once

// XR_MONOLITH_PORT: заглушка DirectInput. На Android ввода DirectInput нет —
// работает SDL2 (src/xrEngine/xr_input.h). Заголовок нужен только для
// сборки кода, который на Windows использовал DInput.
#include <cstdint>

#include "guid.h"

// XR_MONOLITH_PORT: структуры форматов DirectInput (Windows). На Android
// DirectInput не используется, но объявления нужны для компиляции.


// XR_MONOLITH_PORT: идентификаторы устройств DirectInput (Windows GUID).
// На Android DirectInput не используется, но значения нужны для компиляции.
static const GUID GUID_SysMouse = {0x00000248,0x0000,0x0000,{0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
static const GUID GUID_SysKeyboard = {0x0000024b,0x0000,0x0000,{0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};

#define DI_OK 0
// флаги доступа к устройству
#define DISCL_FOREGROUND   0x00000001
#define DISCL_BACKGROUND   0x00000002
#define DISCL_EXCLUSIVE     0x00000010
#define DISCL_NONEXCLUSIVE  0x00000000
#define DISCL_NOWINKEY      0x00000008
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

typedef long HRESULT;

// XR_MONOLITH_PORT: типы-«ручки» DirectInput. Ввод на Android идёт через
// SDL2, но объявления нужны, чтобы собирались заголовки xrInput.
typedef void* DIDEVICEINSTANCE;
struct DIDATAFORMAT
{
    u32 dwSize;
    u32 dwFlags;
    u32 dwX;
    u32 dwY;
    u32 cx;
    u32 cy;
    u32 dwDataOffset;
    u32 dwReserved1;
    u32 dwReserved2;
};

// XR_MONOLITH_PORT: c_dfDIKeyboard/c_dfDIMouse — форматы данных DirectInput
// (в Windows это массивы DIDATAFORMAT). На Android DirectInput не работает,
// поэтому объявляем пустые структуры нужного типа.
static const DIDATAFORMAT c_dfDIKeyboard = {0};
static const DIDATAFORMAT c_dfDIMouse = {0};
static const DIDATAFORMAT c_dfDIMouse2 = {0};

typedef void* LPDIRECTINPUT8;


struct DIDEVICEOBJECTDATA
{
    DWORD dwOfs;
    DWORD dwData;
    DWORD dwFlags;
    DWORD dwTime;
    DWORD dwReportId;
    // XR_MONOLITH_PORT: поля, которые использует код ввода.
    DWORD dwTimeStamp;
    DWORD uAppData;
};

// XR_MONOLITH_PORT: устройство DirectInput на Android отсутствует, но код
// вызывает у него Acquire/Unacquire. Делаем минимальную заглушку.
struct IDirectInputDevice8Stub
{
    void Acquire() {}
    void Unacquire() {}
    // XR_MONOLITH_PORT: DirectInput на Android не используется, но вызовы
    // Release/AddRef остаются в коде — объявляем их пустыми.
    u32 AddRef() { return 1; }
    u32 Release() { return 0; }
    // XR_MONOLITH_PORT: остальные вызовы DirectInput — пустые заглушки.
    void* GetDeviceData(DIDEVICEOBJECTDATA*, u32, u32, u32) { return nullptr; }
    long GetProperty(u32, void*) { return 0; }
    long SetDataFormat(const void*) { return 0; }
    long SetCooperativeLevel(void*, u32) { return 0; }
};
typedef IDirectInputDevice8Stub* LPDIRECTINPUTDEVICE8;
typedef long DIDEVICEOBJECTDATA_DUMMY;
typedef void* DIDEVICEOBJECTINSTANCE;
struct DIDEVICEINSTANCE_DUMMY { int unused; };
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

// XR_MONOLITH_PORT: коды клавиш DirectInput. Ввод на Android идёт через
// SDL2, но код игры использует эти константы (xrEngine/line_edit_control.cpp,
// FDemoRecord.cpp, imgui_base_input.cpp).
#define DIK_ESCAPE               0x01
#define DIK_1                    0x02
#define DIK_2                    0x03
#define DIK_3                    0x04
#define DIK_4                    0x05
#define DIK_5                    0x06
#define DIK_6                    0x07
#define DIK_7                    0x08
#define DIK_8                    0x09
#define DIK_9                    0x0A
#define DIK_0                    0x0B
#define DIK_MINUS                0x0C
#define DIK_EQUALS               0x0D
#define DIK_BACK           0x0E
#define DIK_TAB                  0x0F
#define DIK_Q                    0x10
#define DIK_W                    0x11
#define DIK_E                    0x12
#define DIK_R                    0x13
#define DIK_T                    0x14
#define DIK_Y                    0x15
#define DIK_U                    0x16
#define DIK_I                    0x17
#define DIK_O                    0x18
#define DIK_P                    0x19
#define DIK_LBRACKET             0x1A
#define DIK_RBRACKET             0x1B
#define DIK_RETURN               0x1C
#define DIK_LCONTROL             0x1D
#define DIK_RCONTROL             0x1E
#define DIK_A                    0x1F
#define DIK_S                    0x20
#define DIK_D                    0x21
#define DIK_F                    0x22
#define DIK_G                    0x23
#define DIK_H                    0x24
#define DIK_J                    0x25
#define DIK_K                    0x26
#define DIK_L                    0x27
#define DIK_SEMICOLON            0x28
#define DIK_APOSTROPHE           0x29
#define DIK_GRAVE                0x2A
#define DIK_LSHIFT               0x2B
#define DIK_BACKSLASH            0x2C
#define DIK_Z                    0x2D
#define DIK_X                    0x2E
#define DIK_C                    0x2F
#define DIK_V                    0x30
#define DIK_B                    0x31
#define DIK_N                    0x32
#define DIK_M                    0x33
#define DIK_COMMA                0x34
#define DIK_PERIOD               0x35
#define DIK_SLASH                0x36
#define DIK_RSHIFT               0x37
#define DIK_MULTIPLY       0x38
#define DIK_LMENU          0x39
#define DIK_SPACE                0xe4
#define DIK_CAPITAL        0x3B
#define DIK_F1                   0x3C
#define DIK_F2                   0x3D
#define DIK_F3                   0x3E
#define DIK_F4                   0x3F
#define DIK_F5                   0x40
#define DIK_F6                   0x41
#define DIK_F7                   0x42
#define DIK_F8                   0x43
#define DIK_F9                   0x44
#define DIK_F10                  0x45
#define DIK_F11                  0x46
#define DIK_F12                  0x47
#define DIK_NUMLOCK              0x48
#define DIK_SCROLL               0xe8
#define DIK_UP                   0xC8
#define DIK_LEFT                 0xC9
#define DIK_RIGHT                0xCA
#define DIK_DOWN                 0xCB
#define DIK_RMENU          0x3C
#define DIK_NUMPAD0              0xe1
#define DIK_NUMPAD1              0x4F
#define DIK_NUMPAD2              0x50
#define DIK_NUMPAD3              0x51
#define DIK_NUMPAD4              0x4B
#define DIK_NUMPAD5              0x4C
#define DIK_NUMPAD6              0x4D
#define DIK_NUMPAD7              0x4E
#define DIK_NUMPAD8              0x4A
#define DIK_NUMPAD9              0x49
#define DIK_DIVIDE         0x35
#define DIK_APPS                 0x5D
#define DIK_NUMPADENTER          0x9C
#define DIK_LALT                 0x38
#define DIK_RALT                 0x39
#define DIK_OEM_1          0xBA
#define DIK_OEM_2          0xBF
#define DIK_INSERT               0x52
#define DIK_DELETE               0x53
#define DIK_HOME                 0x54
#define DIK_END                  0x55
#define DIK_PRIOR          0x56
#define DIK_PAUSE                0x57
#define DIK_LWIN                 0x5B
#define DIK_RWIN                 0x5C
// XR_MONOLITH_PORT: коды клавиш цифрового блока, которых не было в
// заглушке (значения — как в DirectInput 8).
#ifndef DIK_NUMPADENTER
#define DIK_NUMPADENTER          0x9C
#endif
#ifndef DIK_NUMPADPERIOD
#define DIK_NUMPADPERIOD         0xe0
#endif
#ifndef DIK_NUMPADEQUALS
#define DIK_NUMPADEQUALS         0x8C
#endif
#ifndef DIK_NUMPADPLUS
#define DIK_NUMPADPLUS           0x56
#endif
#ifndef DIK_NUMPADCOMMA
#define DIK_NUMPADCOMMA    0x7E

// XR_MONOLITH_PORT: коды DirectInput, которых не было в заглушке,
// но используются движком (консоль, ввод мыши).
#ifndef DIK_NEXT
#define DIK_NEXT            0x57
#endif
#ifndef DIMOFS_BUTTON0
#define DIMOFS_BUTTON0      0x0001
#define DIMOFS_BUTTON1      0x0002
#define DIMOFS_BUTTON2      0x0004
#define DIMOFS_BUTTON3      0x0008
#define DIMOFS_BUTTON4      0x0010
#define DIMOFS_BUTTON5      0x0020
#define DIMOFS_BUTTON6      0x0040
#define DIMOFS_BUTTON7      0x0080
#define DIMOFS_WHEEL        0x0100
#define DIMOFS_X            0x8000
#define DIMOFS_Y            0x4000
#endif
#endif

// XR_MONOLITH_PORT: коды, которых не было в заглушке,
// но они используются в imgui_helper.h.
#define DIK_BACKSPACE            0x0E
#define DIK_CAPSLOCK             0x3A
#define DIK_PGUP                 0xe5
#define DIK_PGDN                 0xe6
#define DIK_NUMPADMINUS          0xE2
#define DIK_NUMPADSTAR           0xe7
#define DIK_NUMPADSLASH          0xe9
#define DIK_UNLABELED            0xE3

// XR_MONOLITH_PORT: оставшаяся поверхность DirectInput, которую использует
// код ввода. На Android DirectInput не работает, поэтому вызовы — заглушки.
#define MAPVK_VSC_TO_VK_EX 4
#define SC_MINIMIZE       0xF020
#define SM_SWAPBUTTON     0x0070
#define WC_NO_BEST_FIT_CHARS 0x80000000



inline void* GetKeyboardLayout(u32 /*id*/) { return nullptr; }
inline int ToUnicodeEx(u32 /*vkey*/, u32 /*scancode*/, const void* /*keystate*/, wchar_t* /*buf*/, int /*size*/, u32 /*flags*/, void* /*layout*/) { return 0; }
