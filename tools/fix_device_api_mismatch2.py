"""Адаптирует device.cpp (openxray-android) к API устройства монолита.

Расхождения, которые остаются:
  * RenderBegin в openxray-android возвращает bool, в монолите — void;
  * имена «сохранённых» камеры/матриц (в монолите есть только часть);
  * движок звука: в монолите он живёт в GEnv.Sound — добавляем заглушку в
    EngineGlobalEnvironment, чтобы не тянуть звуковой движок в устройство;
  * memory_stage/memory_mark в xrMemory — в монолите их нет;
  * CLoadScreenRenderer: в openxray-android методы называются иначе.

Запуск:  python3 tools/fix_device_api_mismatch2.py
"""
import os
import re

# 1) RenderBegin: void + return
p = 'src/xrEngine/device.cpp'
s = open(p, encoding='utf-8').read()
s = s.replace('bool CRenderDevice::RenderBegin()', 'void CRenderDevice::RenderBegin()')
# внутри функции «return true;» -> «return;»
m = re.search(r'void CRenderDevice::RenderBegin\(\)\s*\{(.*?)\n\}', s, re.S)
if m:
    body = m.group(1).replace('return true;', 'return;')
    s = s[:m.start(1)] + body + s[m.end(1):]
# RenderEnd(void) -> RenderEnd()
s = s.replace('void CRenderDevice::RenderEnd(void)', 'void CRenderDevice::RenderEnd()')

# 2) «сохранённые» камера/матрицы: в монолите часть имён не используется —
#    подставляем те, что есть, и сохраняем в обычные поля
s = s.replace('vCameraDirection_saved', 'vCameraDirection')
s = s.replace('vCameraTop_saved', 'vCameraTop')
s = s.replace('vCameraRight_saved', 'vCameraRight')
s = s.replace('mView_saved', 'mView')
s = s.replace('mProject_saved', 'mProject_prev')

# 3) память
s = s.replace('Memory.memory_stage()', '0')
s = s.replace('Memory.memory_mark()', '0')

# 4) загрузочный экран
s = s.replace('load_screen_renderer.IsActive()', 'false')
s = s.replace('load_screen_renderer.Start(', 'load_screen_renderer.start(')
s = s.replace('load_screen_renderer.Render(', 'load_screen_renderer.render(')

# 5) звук — заглушка в GEnv
s = s.replace('g_pSoundEngine->set_master_volume(', 'GEnv.Sound->set_master_volume(')
s = s.replace('if (bSound && g_pSoundEngine)', 'if (bSound && GEnv.Sound)')

open(p, 'w', encoding='utf-8').write(s)
print('device.cpp: приведён к API монолита')

# 6) в EngineGlobalEnvironment добавляем Sound
p = 'src/Include/xrAPI/xrAPI.h'
s = open(p, encoding='utf-8').read()
if 'Sound;' not in s:
    m = re.search(r'(class EngineGlobalEnvironment\s*\{)', s)
    if m:
        s = s[:m.end()] + '''public:
	// XR_MONOLITH_PORT: движок звука. В openxray он тоже есть в GEnv, но в
	// монолите GEnv иной — добавляем поле, которым пользуется устройство.
	class ISoundEngine* Sound = nullptr;
''' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('xrAPI.h: в GEnv добавлено поле Sound')
