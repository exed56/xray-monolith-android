"""Финальная подгонка device.cpp под API устройства монолита.

- RenderBegin/RenderEnd в монолите возвращают void — «return false;» в
  обработчике состояния устройства заменяется на «return;».
- GEnv.Sound: в EngineGlobalEnvironment добавляется поле (движок звука).
- memory_stage()/memory_mark() в xrMemory монолита нет — заменяем на 0.

Запуск:  python3 tools/fix_device_api_mismatch3.py
"""
import re

# 1) device.cpp
p = 'src/xrEngine/device.cpp'
s = open(p, encoding='utf-8').read()

# внутри RenderBegin: return false -> return
m = re.search(r'void CRenderDevice::RenderBegin\(\)\s*\{(.*?)\n\}\n', s, re.S)
if m:
    body = m.group(1).replace('return false;', 'return;')
    s = s[:m.start(1)] + body + s[m.end(1):]

# RenderEnd(void) -> RenderEnd()
s = s.replace('void CRenderDevice::RenderEnd(void)', 'void CRenderDevice::RenderEnd()')

# память
s = re.sub(r'Memory\.memory_stage\(\)', '0', s)
s = re.sub(r'Memory\.memory_mark\(\)', '0', s)
open(p, 'w', encoding='utf-8').write(s)
print('device.cpp: возвраты и вызовы памяти исправлены')

# 2) GEnv.Sound
p = 'src/Include/xrAPI/xrAPI.h'
s = open(p, encoding='utf-8').read()
if 'Sound;' not in s:
    m = re.search(r'(class\s+EngineGlobalEnvironment[^{]*\{)', s)
    if m:
        s = s[:m.end()] + '''
public:
	// XR_MONOLITH_PORT: движок звука — в openxray он тоже есть в GEnv, но в
	// монолите GEnv иной, поэтому добавляем поле, которым пользуется устройство.
	class ISoundEngine* Sound = nullptr;
''' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('xrAPI.h: в GEnv добавлено поле Sound')
    else:
        print('EngineGlobalEnvironment не найден')
else:
    print('поле Sound уже есть')
