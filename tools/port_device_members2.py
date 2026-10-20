"""Доводит device.cpp/device.h до состояния openxray-android.

1. device.cpp включает «xrScriptEngine/script_space.hpp» — такого модуля в
   монолите нет (скриптовый движок в xrServerEntities) — include убираем.
2. В CRenderDeviceBase добавляется m_allowWindowDrag (окно можно
   перетаскивать) и IsWindowDraggable() — нужны Device_mode.cpp.

Запуск:  python3 tools/port_device_members2.py
"""
import re

# 1) лишний include
p = 'src/xrEngine/device.cpp'
s = open(p, encoding='utf-8').read()
s = s.replace('#include "xrScriptEngine/script_space.hpp"\n\n', '')
open(p, 'w', encoding='utf-8').write(s)
print('device.cpp: убран include xrScriptEngine/script_space.hpp')

# 2) m_allowWindowDrag
p = 'src/xrEngine/device.h'
s = open(p, encoding='utf-8').read()
if 'm_allowWindowDrag' not in s:
    m = re.search(r'(\tSDL_Window\* m_sdlWnd\{\};\n)', s)
    if m:
        s = s[:m.end()] + \
            '\t// XR_MONOLITH_PORT: окно можно перетаскивать (оконный режим)\n' \
            '\tbool m_allowWindowDrag{};\n' + s[m.end():]
        m2 = re.search(r'(\tvoid SetWindowDraggable\(bool draggable\);\n)', s)
        if m2:
            s = s[:m2.end()] + '\tbool IsWindowDraggable() const { return m_allowWindowDrag; }\n' + s[m2.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('device.h: добавлены m_allowWindowDrag и IsWindowDraggable')
    else:
        print('поле m_sdlWnd не найдено')
else:
    print('m_allowWindowDrag уже есть')
