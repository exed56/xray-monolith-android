"""Тип vid_mode_token в определении (xrAPI_globals.cpp) + заглушки устройства.

1. xrAPI_globals.cpp определяет vid_mode_token как xr_token*, а объявление
   в xrAPI.h — как карта (см. Device_mode.cpp). Приводим определение к
   объявлению.
2. Device_mode.cpp (код монолита) вызывает методы CRenderDevice, которых
   нет в openxray-версии: CleanupVideoModes, SetWindowDraggable, а также
   использует psDeviceMode. Добавляем их в интерфейс устройства.

Запуск:  python3 tools/fix_vid_mode_token_def.py
"""
import re

# 1) определение
p = 'src/xrCore/xrAPI_globals.cpp'
s = open(p, encoding='utf-8').read()
s = s.replace('XRCORE_API xr_token* vid_mode_token = nullptr;',
              'XRCORE_API xr_map<u32, xr_vector<xr_token>> vid_mode_token;')
open(p, 'w', encoding='utf-8').write(s)
print('xrAPI_globals.cpp: тип vid_mode_token приведён к карте')

# 2) методы устройства
p = 'src/xrEngine/device.h'
s = open(p, encoding='utf-8').read()
if 'CleanupVideoModes' not in s:
    anchor = '\tvirtual void SetWindowDraggable'
    if anchor in s:
        s = s.replace(anchor,
                      '\t// XR_MONOLITH_PORT: методы из Device_mode.cpp (код монолита),\n'
                      '\t// которых нет в openxray-версии устройства.\n'
                      '\tvirtual void CleanupVideoModes() {}\n' + anchor, 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('device.h: CleanupVideoModes добавлен')
else:
    print('CleanupVideoModes уже есть')
