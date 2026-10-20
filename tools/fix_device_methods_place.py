"""Определения методов устройства — в том же классе, где они объявлены.

device.cpp (из openxray-android) определяет RenderBegin/RenderEnd/
CalcFrameStats и PreCache(u32, u32). В монолите:

  * RenderBegin/RenderEnd/CalcFrameStats не объявлены вовсе;
  * PreCache в CRenderDevice уже есть, но с другой сигнатурой
    (PreCache(amount, draw_loadscreen, wait_input)).

Поэтому объявления добавляются в CRenderDevice, а метод PreCache из
device.cpp переименовывается в PreCacheEx, чтобы не конфликтовать.

Запуск:  python3 tools/fix_device_methods_place.py
"""
import re

# 1) объявления в CRenderDevice
p = 'src/xrEngine/device.h'
s = open(p, encoding='utf-8').read()
# убираем прежние объявления из CRenderDeviceBase
s = s.replace('''	// XR_MONOLITH_PORT: объявления из device.cpp (openxray-android), которых
	// нет в API монолита.
	virtual void RenderBegin();
	virtual void RenderEnd();
	virtual void PreCache(u32 frames, u32 min_frame_time);
	virtual void CalcFrameStats();
''', '')

lines = s.split('\n')
for i, l in enumerate(lines):
    if l.startswith('class ENGINE_API CRenderDevice : public CRenderDeviceBase'):
        j = i
        while j < len(lines) and '{' not in lines[j]:
            j += 1
        decls = ['',
                 'public:',
                 '\t// XR_MONOLITH_PORT: объявления из device.cpp (openxray-android), которых',
                 '\t// нет в API монолита.',
                 '\tvirtual void RenderBegin();',
                 '\tvirtual void RenderEnd();',
                 '\tvirtual void CalcFrameStats();',
                 '\tvirtual void PreCacheEx(u32 frames, u32 min_frame_time);']
        lines[j + 1:j + 1] = decls
        break
open(p, 'w', encoding='utf-8').write('\n'.join(lines))
print('device.h: объявления перенесены в CRenderDevice')

# 2) переименование PreCache в device.cpp
p = 'src/xrEngine/device.cpp'
s = open(p, encoding='utf-8').read()
s = re.sub(r'\bCRenderDevice::PreCache\(', 'CRenderDevice::PreCacheEx(', s)
# вызовы внутри класса
s = re.sub(r'(?<![\w:.>])PreCache\((\d+),\s*(\d+)\)', r'PreCacheEx(\1, \2)', s)
open(p, 'w', encoding='utf-8').write(s)
print('device.cpp: PreCache -> PreCacheEx')
