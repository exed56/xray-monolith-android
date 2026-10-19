"""Пакет правок K: Windows-заголовки, файлы openxray, пути include.

Запуск:  python3 tools/fix_batch_k.py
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


# --- 1) заглушки Windows-заголовков -----------------------------------------
STUBS = {
    'dxerr.h': '''#pragma once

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
''',
    'initguid.h': '''#pragma once

// XR_MONOLITH_PORT: заглушка initguid.h. Определения GUID на Windows
// генерируются компилятором; на других платформах не нужны.
#define INITGUID
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8)
''',
    'mmsystem.h': '''#pragma once

// XR_MONOLITH_PORT: заглушка Windows Multimedia. Звук на Android идёт через
// OpenAL Soft.
#include <cstdint>

#define MMSYSERR_NOERROR 0
#define TIMERR_NOERROR 0
#define MCI_NO_ERROR 0

typedef unsigned int MMRESULT;
typedef unsigned int UINT;
typedef unsigned long DWORD;
typedef unsigned long* LPDWORD;
typedef DWORD* LPTIMECALLBACK;
''',
    'process.h': '''#pragma once

// XR_MONOLITH_PORT: заглушка process.h. Нужны _getpid и подобные.
#include <cstdint>
#include <unistd.h>

inline int _getpid() { return (int)getpid(); }
inline unsigned long _getcwd(char* buf, unsigned long size) { return (unsigned long)getcwd(buf, size); }
''',
}

for name, body in STUBS.items():
    p = 'src/Common/compat/' + name
    if not os.path.exists(p):
        write(p, body)
        log.append('создана заглушка %s' % name)

# --- 2) файлы openxray, которых нет в монолите -----------------------------
for rel, dst in (('xrGame/climableobject.h', 'src/xrGame/climableobject.h'),
                 ('xrGame/embedded_resources_management.h',
                  'src/xrGame/embedded_resources_management.h')):
    src = os.path.join(OPX, rel)
    if os.path.exists(src) and not os.path.exists(dst):
        shutil.copyfile(src, dst)
        log.append('скопирован %s' % rel)

# --- 3) анимация: у openxray свой заголовок, у монолита свой ---------------
sub_once('src/Include/xrRender/animation_blend.h',
         '#include "xrCore/Animation/SkeletonMotions.hpp"',
         '// XR_MONOLITH_PORT: в дереве монолита своя система анимации\n'
         '// (src/xrEngine/SkeletonMotions.h).\n'
         '#include "../../xrEngine/SkeletonMotions.h"',
         'animation_blend.h: анимация монолита')

# --- 4) gif_lib.h: путь к giflib -------------------------------------------
p = 'src/xrCore/CMakeLists.txt'
s = read(p)
if 'giflib' not in s:
    s = s.replace('target_include_directories(xrCore PUBLIC',
                  'target_include_directories(xrCore PUBLIC\n'
                  '    "${CMAKE_SOURCE_DIR}/src/3rd party/giflib"')
    write(p, s)
    log.append('xrCore: путь к giflib')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
