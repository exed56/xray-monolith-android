"""Переносит SDL-окно в CRenderDeviceBase (нужно Device_mode.cpp).

Device_mode.cpp (из монолита) управляет окном через SDL2 и обращается к
m_sdlWnd. В openxray-android это поле есть в классе устройства, в
апстримной версии — нет.

Запуск:  python3 tools/port_sdl_window_member.py
"""
import re

p = 'src/xrEngine/device.h'
s = open(p, encoding='utf-8').read()

if 'm_sdlWnd' not in s:
    m = re.search(r'(class ENGINE_API CRenderDeviceBase[^{]*\{\n)', s)
    if m:
        block = ('public:\n'
                 '\t// XR_MONOLITH_PORT: главное окно приложения (SDL2). Нужно\n'
                 '\t// Device_mode.cpp и коду обработки событий окна.\n'
                 '\tSDL_Window* m_sdlWnd{};\n\n')
        s = s[:m.end()] + block + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('device.h: добавлено поле m_sdlWnd')
    else:
        print('класс CRenderDeviceBase не найден')
else:
    print('поле уже есть')
