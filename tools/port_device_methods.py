"""Добавляет в CRenderDeviceBase методы управления окном и недостающие флаги.

Device_mode.cpp (из монолита) реализует управление окном и видеорежимами
через SDL2. В апстримной версии движка (openxray) этих методов нет, хотя
вызовы есть в device.cpp.

Также добавляются недостающие значения перечисления psDeviceFlags:
rsWindowed и rsWindowedBorderless (в openxray-android они есть).

Запуск:  python3 tools/port_device_methods.py
"""
import re

# 1) методы CRenderDeviceBase
p = 'src/xrEngine/device.h'
s = open(p, encoding='utf-8').read()

DECLS = '''public:
	// XR_MONOLITH_PORT: управление окном и видеорежимами (SDL2). Реализация
	// — в Device_mode.cpp; в апстримной версии движка этих методов нет.
	void UpdateWindowProps();
	void UpdateWindowRects();
	void SelectResolution(bool windowed);
	void FillVideoModes();
	void CleanupVideoModes();
	void SetWindowDraggable(bool draggable);
	void OnErrorDialog(bool beforeDialog);
	void OnFatalError();
'''

if 'void FillVideoModes();' not in s:
    m = re.search(r'(class ENGINE_API CRenderDeviceBase[^{]*\{\n)', s)
    if m:
        s = s[:m.end()] + DECLS + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('device.h: методы управления окном добавлены в CRenderDeviceBase')
    else:
        print('класс CRenderDeviceBase не найден')
else:
    print('методы уже объявлены')

# 2) флаги окна
p = 'src/xrEngine/defines.h'
s = open(p, encoding='utf-8').read()
if 'rsWindowed' not in s:
    anchor = '\trsFullscreen = (1ul << 0ul),\n'
    s = s.replace(anchor, anchor +
                  '\t// XR_MONOLITH_PORT: режимы окна (из openxray-android)\n'
                  '\trsWindowed = (1ul << 6ul),\n'
                  '\trsWindowedBorderless = (1ul << 7ul),\n', 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('defines.h: добавлены rsWindowed и rsWindowedBorderless')
else:
    print('флаги уже есть')
