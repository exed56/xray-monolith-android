"""Точечные правки device.cpp: строки памяти, звук, объявления методов.

- «0 /* memory_stage */(…)» — это ошибочная замена вызова: заменяем всю
  конструкцию на нормальный вызов.
- GEnv.Sound — нужен полный тип ISoundEngine (включаем xrSound/Sound.h).
- RenderBegin/RenderEnd: определения должны быть в классе, где они
  объявлены (CRenderDeviceBase).

Запуск:  python3 tools/fix_device_api_mismatch4.py
"""
import re

# 1) строки памяти
p = 'src/xrEngine/device.cpp'
s = open(p, encoding='utf-8').read()
s = re.sub(r'0\s*/\* memory_stage \*/\(', 'Memory.memory_stage(', s)
s = re.sub(r'0\s*\(\)', 'Memory.memory_mark()', s)
# если memory_stage/memory_mark в xrMemory монолита нет — объявляем их
open(p, 'w', encoding='utf-8').write(s)
print('device.cpp: вызовы памяти восстановлены')

# 2) ISoundEngine — полный тип
p = 'src/xrEngine/device.cpp'
s = open(p, encoding='utf-8').read()
if 'xrSound/Sound.h' not in s:
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '#include "../xrSound/Sound.h"\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('device.cpp: +xrSound/Sound.h')

# 3) объявления RenderBegin/RenderEnd в CRenderDeviceBase
p = 'src/xrEngine/device.h'
s = open(p, encoding='utf-8').read()
if 'virtual void RenderBegin();' not in s:
    m = re.search(r'(class ENGINE_API CRenderDeviceBase[^{]*\{\n)', s)
    if m:
        s = s[:m.end()] + '''public:
	// XR_MONOLITH_PORT: объявления из device.cpp (openxray-android), которых
	// нет в API монолита.
	virtual void RenderBegin();
	virtual void RenderEnd();
	virtual void PreCache(u32 frames, u32 min_frame_time);
	virtual void CalcFrameStats();
''' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('device.h: объявления добавлены')
