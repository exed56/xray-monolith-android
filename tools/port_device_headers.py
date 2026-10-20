"""Переносит pure.h и device.h из openxray-android.

Файл device.cpp в порте — из openxray-android (SDL2-устройство), и он
рассчитан на соответствующие заголовки. Заголовки монолита (pure.h,
device.h) отличаются: в pure.h используется другая схема регистрации
сообщений (DECLARE_MESSAGE_CL с соглашением вызова), в device.h нет
части методов устройства.

Скрипт переносит оба заголовка, приводя пути include к локальным.

Запуск:  python3 tools/port_device_headers.py [--revert]
"""
import os
import shutil
import sys

SRC = '/home/lesad/project/stalker-mobilw/openxray-android/src'
DST = '/home/lesad/project/stalker-mobilw/monolith-android'
BACKUP = '/tmp/opencode'

REPL = [
    ('#include "xrCore/', '#include "../xrCore/'),
    ('#include "xrCommon/', '#include "../xrCommon/'),
    ('#include "xrScriptEngine/ScriptExporter.hpp"', ''),
    ('#include "editor_base.h"', ''),
    ('#include "Include/xrRender/FactoryPtr.h"', '#include "../Include/xrRender/FactoryPtr.h"'),
    ('#include "xrEngine/', '#include "../xrEngine/'),
    ('#include "../xrCore/fastdelegate.h"', '#include "../3rd party/fastdelegate/fastdelegate.h"'),
    ('XRAPI_API', 'ENGINE_API'),
]

if '--revert' in sys.argv:
    for f in ('src/xrEngine/pure.h', 'src/xrEngine/device.h'):
        src = os.path.join(BACKUP, os.path.basename(f) + '.monolith')
        if os.path.exists(src):
            shutil.copyfile(src, os.path.join(DST, f))
            print('возвращён', f)
    raise SystemExit(0)

for f in ('src/xrEngine/pure.h', 'src/xrEngine/device.h'):
    s = open(os.path.join(SRC, f.replace('src/', '', 1)), encoding='utf-8', errors='ignore').read()
    for a, b in REPL:
        s = s.replace(a, b)
    # сохраняем копию монолитской версии
    orig = os.path.join(DST, f)
    if os.path.exists(orig):
        shutil.copyfile(orig, os.path.join(BACKUP, os.path.basename(f) + '.monolith'))
    open(orig, 'w', encoding='utf-8').write(s)
    print('перенесён', f)
