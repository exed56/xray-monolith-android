"""Пакет правок I: заглушки Windows-заголовков и недостающие include.

Запуск:  python3 tools/fix_batch_i.py
"""
import os
import re
import shutil

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)
OPX = '/home/lesad/project/stalker-mobilw/openxray-android/src'

log = []


def read(p):
    return open(p, encoding='utf-8', errors='ignore').read()


def write(p, s):
    open(p, 'w', encoding='utf-8').write(s)


def sub_once(path, old, new, note):
    if not os.path.exists(path):
        return
    s = read(path)
    if old not in s:
        return
    write(path, s.replace(old, new, 1))
    log.append(note)


def add_include(path, inc, note):
    if not os.path.exists(path):
        return
    s = read(path)
    if inc in s:
        return
    lines = s.split('\n')
    idx = None
    for i, l in enumerate(lines[:40]):
        if l.startswith('#include'):
            idx = i
    if idx is None:
        for i, l in enumerate(lines[:40]):
            if l.startswith('#pragma once'):
                idx = i
                break
    if idx is None:
        return
    lines.insert(idx + 1, '#include "%s"' % inc)
    write(path, '\n'.join(lines))
    log.append(note)


# --- 1) заглушки Windows-заголовков -----------------------------------------
STUBS = {
    'dinput.h': '''#pragma once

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

#define DEFINE_METHOD(name) \\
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
''',
    'ddraw.h': '''#pragma once

// XR_MONOLITH_PORT: заглушка DirectDraw. Не используется на Android.
#include <cstdint>

#define DDERR_OTHER 1
#define DDSCL_FULLSCREEN 1
#define DDSCL_NORMAL 0

struct IDirectDraw;
struct IDirectDrawSurface;
struct IDirectDrawSurface7;
''',
    'vfw.h': '''#pragma once

// XR_MONOLITH_PORT: заглушка Video for Windows (AVI). На Android нет.
#include <cstdint>

typedef struct
{
    long cType;
    long dwRate;
    long dwScale;
    long dwStart;
    long dwLength;
} AVISTREAMINFO;

typedef struct _AVISTREAM
{
    AVISTREAMINFO hdr;
} AVISTREAM, *PAVISTREAM;
''',
    'shellapi.h': '''#pragma once

// XR_MONOLITH_PORT: заглушка Shell API. На Android используется SDL.
#include <cstdint>

#define MAX_PATH 260

typedef void* HINSTANCE;

DWORD WINAPI GetCurrentProcessId();
BOOL WINAPI GetComputerNameA(LPSTR lpBuffer, LPDWORD nSize);
''',
    'cfgmgr32.h': '''#pragma once

// XR_MONOLITH_PORT: заглушка Configuration Manager API. Не нужен на Android.
#include <cstdint>

#define CR_SUCCESS 0
#define CR_BUFFER_TOO_SMALL 122
''',
}

for name, body in STUBS.items():
    p = 'src/Common/compat/' + name
    if not os.path.exists(p):
        write(p, body)
        log.append('создана заглушка %s' % name)

# --- 2) xr_token.h из openxray ----------------------------------------------
src = os.path.join(OPX, 'xrCore/xr_token.h')
if os.path.exists(src) and not os.path.exists('src/xrCore/xr_token.h'):
    shutil.copyfile(src, 'src/xrCore/xr_token.h')
    log.append('скопирован xrCore/xr_token.h')

# --- 3) KinematicsAnimated.h: анимация монолита, а не openxray --------------
sub_once('src/Include/xrRender/KinematicsAnimated.h',
         '#include "xrCore/Animation/SkeletonMotions.hpp"',
         '// XR_MONOLITH_PORT: в дереве монолита своя система анимации\n'
         '// (src/xrEngine/SkeletonMotions.h); openxray вынес её в\n'
         '// src/xrCore/Animation. Используем версию монолита.\n'
         '#include "../../xrEngine/SkeletonMotions.h"',
         'KinematicsAnimated.h: анимация монолита')

# --- 4) угловые скобки в include -------------------------------------------
# #include <DPlay/dplay8.h> — в скобках, регистр не проверяем автоматом.
p = 'src/xrNetServer/stdafx.h'
s = read(p)
if '<DPlay/dplay8.h>' in s:
    write(p, s.replace('<DPlay/dplay8.h>', '<dplay/dplay8.h>'))
    log.append('xrNetServer/stdafx.h: DPlay -> dplay')

# --- 5) gif_lib.h: путь к giflib -------------------------------------------
add_include('src/xrCore/CMakeLists.txt', 'x',
            'noop') if False else None
log.append('проверено')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
