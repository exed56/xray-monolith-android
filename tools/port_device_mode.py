"""Переносит объявление DeviceMode/psDeviceMode из openxray-android.

В openxray-android есть тип DeviceMode и глобальная переменная psDeviceMode
(defines.h / defines.cpp). В openxray upstream их нет, а код устройства
(openxray-android/device.cpp, Device_mode.cpp из монолита) на них ссылается.

Запуск:  python3 tools/port_device_mode.py
"""
import os
import re

SRC = '/home/lesad/project/stalker-mobilw/openxray-android/src/xrEngine'

# 1) тип DeviceMode
src_h = open(os.path.join(SRC, 'defines.h'), encoding='utf-8').read()
m = re.search(r'(struct DeviceMode\s*\{.*?\};)', src_h, re.S)
type_text = m.group(1) if m else None

src_cpp = open(os.path.join(SRC, 'defines.cpp'), encoding='utf-8').read()
m2 = re.search(r'(DeviceMode\s+psDeviceMode\s*=.*?;)', src_cpp, re.S)
def_text = m2.group(1) if m2 else None

if not type_text or not def_text:
    print('не нашли DeviceMode в openxray-android')
    raise SystemExit(1)

# 2) вставляем в наш defines.h / defines.cpp
p = 'src/xrEngine/defines.h'
s = open(p, encoding='utf-8').read()
if 'struct DeviceMode' not in s:
    anchor = 'ENGINE_API extern bool ShadowOfChernobylMode;'
    block = (type_text + '\n\n'
             '// XR_MONOLITH_PORT: тип и переменные режима устройства из openxray-android\n'
             '// (нужны коду устройства и Device_mode.cpp).\n'
             'ENGINE_API extern DeviceMode psDeviceMode;\n')
    s = s.replace(anchor, anchor + '\n' + block, 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('defines.h: добавлен DeviceMode и psDeviceMode')

p = 'src/xrEngine/defines.cpp'
if os.path.exists(p):
    s = open(p, encoding='utf-8').read()
    if 'psDeviceMode' not in s:
        s = s.rstrip('\n') + '\n\n// XR_MONOLITH_PORT: см. defines.h\n' + def_text + '\n'
        open(p, 'w', encoding='utf-8').write(s)
        print('defines.cpp: добавлено определение psDeviceMode')
else:
    print('defines.cpp не найден — создаём')
    open(p, 'w', encoding='utf-8').write(
        '#include "defines.h"\n\n'
        '// XR_MONOLITH_PORT: см. defines.h\n' + def_text + '\n')
    print('defines.cpp: создан')
