"""Правки после неудачного переноса полей устройства.

1. xrAPI.h: для xr_map<u32, xr_vector<xr_token>> нужны базовые типы —
   подключаем xrCore/_types.h.
2. device.h: m_allowWindowDrag должен лежать рядом с m_sdlWnd (в
   CRenderDeviceBase), а не в интерфейсе IRenderDevice.

Запуск:  python3 tools/fix_device_members3.py
"""
import re

# 1) xrAPI.h
p = 'src/Include/xrAPI/xrAPI.h'
s = open(p, encoding='utf-8').read()
if '#include "xrCore/_types.h"' not in s and '#include "xrCore/_vector.h"' not in s:
    m = re.search(r'#pragma once\n', s)
    if m:
        s = s[:m.end()] + '\n#include "xrCore/_types.h"\n#include "xrCore/_vector.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('xrAPI.h: добавлены include базовых типов')
else:
    print('xrAPI.h: include уже есть')

# 2) device.h — переносим m_allowWindowDrag к m_sdlWnd
p = 'src/xrEngine/device.h'
s = open(p, encoding='utf-8').read()
s = s.replace('''	// XR_MONOLITH_PORT: окно можно перетаскивать (оконный режим)
	bool m_allowWindowDrag{};
''', '')
if 'bool m_allowWindowDrag{};' not in s:
    m = re.search(r'(\tSDL_Window\* m_sdlWnd\{\};\n)', s)
    if m:
        s = s[:m.end()] + \
            '\t// XR_MONOLITH_PORT: окно можно перетаскивать (оконный режим)\n' \
            '\tbool m_allowWindowDrag{};\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('device.h: m_allowWindowDrag перенесён в CRenderDeviceBase')
    else:
        print('m_sdlWnd не найден')
else:
    print('m_allowWindowDrag уже на месте')
