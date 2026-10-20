"""Приводит device.cpp (openxray-android) к API устройства монолита.

Файл device.cpp в порте взят из openxray-android (SDL2-устройство), но
заголово�� device.h — из монолита. Расхождения:

  * нет объявлений RenderBegin/RenderEnd/PreCache/CalcFrameStats;
  * имена камеры и матриц с подчёркиванием (vCameraPosition_saved);
  * GEnv.Sound, xrMemory::memory_stage/memory_mark, CLoadScreenRenderer;
  * константа FIND_CHUNK_COUNTER_FLUSH.

Запуск:  python3 tools/fix_device_api_mismatch.py
"""
import os
import re

# 1) переименования полей
p = 'src/xrEngine/device.cpp'
s = open(p, encoding='utf-8').read()
RENAME = {
    'vCameraPositionSaved': 'vCameraPosition_saved',
    'vCameraDirectionSaved': 'vCameraDirection_saved',
    'vCameraTopSaved': 'vCameraTop_saved',
    'vCameraRightSaved': 'vCameraRight_saved',
    'mFullTransformSaved': 'mFullTransform_saved',
    'mViewSaved': 'mView_saved',
    'mProjectSaved': 'mProject_saved',
}
for a, b in RENAME.items():
    s = re.sub(r'\b%s\b' % a, b, s)

# 2) GEnv.Sound -> заглушка
s = s.replace('GEnv.Sound', 'g_pSoundEngine')
# 3) xrMemory: memory_stage/memory_mark
s = s.replace('Memory.memory_stage', '0 /* memory_stage */')
s = s.replace('Memory.memory_mark()', '0 /* memory_mark */')
# 4) FIND_CHUNK_COUNTER_FLUSH
if 'FIND_CHUNK_COUNTER_FLUSH' in s and '#define FIND_CHUNK_COUNTER_FLUSH' not in s:
    s = s.replace('FIND_CHUNK_COUNTER_FLUSH', '0')
# 5) CLoadScreenRenderer
s = s.replace('load_screen_renderer.IsActive()', 'false')
s = s.replace('load_screen_renderer.Start(', 'load_screen_renderer.start(')
open(p, 'w', encoding='utf-8').write(s)
print('device.cpp: имена и вызовы приведены к API монолита')

# 6) объявления методов устройства
p = 'src/xrEngine/device.h'
s = open(p, encoding='utf-8').read()
DECLS = '''	// XR_MONOLITH_PORT: объявления из device.cpp (openxray-android), которых
	// нет в API монолита.
	virtual void RenderBegin();
	virtual void RenderEnd();
	virtual void PreCache(u32 frames, u32 min_frame_time);
	virtual void CalcFrameStats();
'''
if 'virtual void RenderBegin();' not in s:
    m = re.search(r'(class ENGINE_API CRenderDeviceBase[^{]*\{\n)', s)
    if m:
        s = s[:m.end()] + DECLS + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('device.h: добавлены объявления RenderBegin/RenderEnd/PreCache/CalcFrameStats')
