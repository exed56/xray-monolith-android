#pragma once

// XR_MONOLITH_PORT: заглушка <windows.h> для Android.
//
// Движок X-Ray написан под Win32 и очень часто включает <windows.h> напрямую
// (в ядре, в слоях рендера, в физике, в UI). На Android такого заголовка нет,
// а переписывать тысячи включений — нереально.
//
// Поэтому на Android подставляется этот файл: он тянет xrCore_platform.h,
// который через Platform.hpp -> PlatformLinux.inl поднимает весь нужный набор
// типов Win32 (DWORD, HANDLE, LPSTR, CRITICAL_SECTION, SRWLOCK, LARGE_INTEGER,
// HRESULT, _alloca, __try через #ifdef и т.д.).
//
// Файл попадает в -I ТОЛЬКО для Android. На Windows настоящий windows.h из
// SDK имеет приоритет и этот каталог не добавляется вовсе.

#include "../../xrCore/xrCore_platform.h"

// XR_MONOLITH_PORT: часть Win32 API, которую движок вызывает напрямую.
// На Android реализуем через SDL.
#include <SDL.h>

inline BOOL GetCursorPos(POINT* pt)
{
    if (!pt) return FALSE;
    int x = 0, y = 0;
    SDL_GetMouseState(&x, &y);
    pt->x = (long)x;
    pt->y = (long)y;
    return TRUE;
}

// дескриптор модуля — в Android всегда один «модуль»
inline HMODULE GetModuleHandle(LPCSTR /*module*/)
{
    return (HMODULE)1;
}

// XR_MONOLITH_PORT: соглашения о вызове Win32 (на Windows — макросы из
// winnt.h). Здесь все пустые: соглашение о вызове на других платформах не
// учитывается.
#ifndef APIENTRY
#define APIENTRY
#endif
#ifndef PASCAL
#define PASCAL
#endif
#ifndef FAR
#define FAR
#endif

// XR_MONOLITH_PORT: типы и функции Win32, которые движок вызывает напрямую.
typedef wchar_t WCHAR;
typedef unsigned long ULONG;
typedef unsigned long DWORD_PTR_L;
typedef long LONG_PTR_L;

// Мониторы (на Android один экран)
#ifndef MONITOR_DEFAULTTOPRIMARY
#define MONITOR_DEFAULTTOPRIMARY 0
#define MONITOR_PRIMARY          1
#define MONITORENUM             2
#endif

#ifndef ERROR_SUCCESS
#define ERROR_SUCCESS            0L
#define ERROR_INVALID_HANDLE     6L
#define ERROR_FILE_NOT_FOUND     2L
#define ERROR_PATH_NOT_FOUND     3L
#define ERROR_ACCESS_DENIED      5L
#define ERROR_NOT_ENOUGH_MEMORY  8L
#endif
typedef long HRESULT_;

inline BOOL SetCursorPos(int /*x*/, int /*y*/) { return TRUE; }

// Виртуальные клавиши Windows (нужны консоли и обработке ввода)
#ifndef VK_CAPITAL
#define VK_CAPITAL          0x14
#define VK_SHIFT            0x10
#define VK_CONTROL          0x11
#define VK_MENU             0x12
#define VK_PAUSE            0x13
#define VK_BACK             0x08
#define VK_TAB              0x09
#define VK_ESCAPE           0x1B
#define VK_SPACE            0x20
#define VK_PRIOR            0x21
#define VK_NEXT             0x22
#define VK_END              0x23
#define VK_HOME             0x24
#define VK_LEFT             0x25
#define VK_UP               0x26
#define VK_RIGHT            0x27
#define VK_DOWN             0x28
#define VK_SELECT           0x29
#define VK_PRINT            0x2A
#define VK_EXECUTE          0x2B
#define VK_SNAPSHOT         0x2C
#define VK_INSERT           0x2D
#define VK_DELETE           0x2E
#define VK_HELP             0x2F
#define VK_NUMLOCK          0x90
#define VK_SCROLL           0x91
#define VK_F1               0x70
#define VK_F2               0x71
#define VK_F3               0x72
#define VK_F4               0x73
#define VK_F5               0x74
#define VK_F6               0x75
#define VK_F7               0x76
#define VK_F8               0x77
#define VK_F9               0x78
#define VK_F10              0x79
#define VK_F11              0x7A
#define VK_F12              0x7B
#define VK_NUMPAD0          0x60
#define VK_NUMPAD1          0x61
#define VK_NUMPAD2          0x62
#define VK_NUMPAD3          0x63
#define VK_NUMPAD4          0x64
#define VK_NUMPAD5          0x65
#define VK_NUMPAD6          0x66
#define VK_NUMPAD7          0x67
#define VK_NUMPAD8          0x68
#define VK_NUMPAD9          0x69
#define VK_MULTIPLY         0x6A
#define VK_ADD              0x6B
#define VK_SEPARATOR        0x6C
#define VK_SUBTRACT         0x6D
#define VK_DECIMAL          0x6E
#define VK_DIVIDE           0x6F
#define VK_LWIN             0x5B
#define VK_RWIN             0x5C
#define VK_APPS             0x5D
#endif

// Раскладка клавиатуры (HKL) — на Android всегда одна
typedef void* HKL;

// Атрибуты файлов Win32
#ifndef FILE_ATTRIBUTE_NORMAL
#define FILE_ATTRIBUTE_NORMAL   0x00000080
#define FILE_ATTRIBUTE_READONLY  0x00000001
#define FILE_ATTRIBUTE_HIDDEN    0x00000002
#define FILE_ATTRIBUTE_SYSTEM    0x00000004
#define FILE_ATTRIBUTE_DIRECTORY 0x00000010
#define FILE_ATTRIBUTE_ARCHIVE   0x00000020
#endif

// Функции Win32, которые движок вызывает напрямую
inline int GetKeyState(int /*vkey*/) { return 0; }
inline BOOL SetFileAttributes(LPCSTR /*name*/, DWORD /*attr*/) { return TRUE; }
// мониторы: на Android экран один
inline void* MonitorFromPoint(POINT /*pt*/, DWORD /*flags*/) { return (void*)1; }

// события/курсор/время Win32
inline BOOL SetEvent(HANDLE /*h*/) { return TRUE; }
inline BOOL ResetEvent(HANDLE /*h*/) { return TRUE; }

// размеры экрана (Windows) — на Android берём из SDL
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define SM_CMONITOR 2
#define SM_CXSCREEN 0

inline int GetSystemMetrics(int /*index*/) { return 0; }
inline HANDLE CreateEventW(void* /*attr*/, BOOL /*manual*/, BOOL /*initial*/, LPCSTR /*name*/) { return (HANDLE)1; }
inline HANDLE CreateEventA(void* /*attr*/, BOOL /*manual*/, BOOL /*initial*/, LPCSTR /*name*/) { return (HANDLE)1; }
inline HANDLE CreateEvent(void* attr, BOOL manual, BOOL initial, LPCSTR name) { return (HANDLE)1; }
inline BOOL ClientToScreen(HWND /*hwnd*/, LPPOINT /*pt*/) { return TRUE; }
inline BOOL GetLocalTime(SYSTEMTIME* /*st*/) { return TRUE; }
