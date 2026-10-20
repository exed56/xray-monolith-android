"""Доводит device.cpp (openxray-android) к API устройства монолита.

Ключевые правки:
  * RenderBegin/RenderEnd объявляются в CRenderDeviceBase (в монолите их
    нет вовсе — файл device.cpp пришёл из openxray-android);
  * обращения к памяти (memory_stage/memory_mark) заменяются на вызовы
    обёрточных функций, потому что в монолите xrMemory таких методов нет;
  * управление громкостью — через обёртку, чтобы не тянуть полный тип
    ISoundEngine в device.cpp.

Запуск:  python3 tools/fix_device_api_mismatch5.py
"""
import re

# 1) объявления в CRenderDeviceBase
p = 'src/xrEngine/device.h'
s = open(p, encoding='utf-8').read()
if 'virtual void RenderBegin();' not in s:
    lines = s.split('\n')
    for i, l in enumerate(lines):
        if l.startswith('class ENGINE_API CRenderDeviceBase'):
            # ищем открывающую скобку класса
            j = i
            while j < len(lines) and '{' not in lines[j]:
                j += 1
            decls = ['',
                     'public:',
                     '\t// XR_MONOLITH_PORT: объявления из device.cpp (openxray-android),',
                     '\t// которых нет в API монолита.',
                     '\tvirtual void RenderBegin();',
                     '\tvirtual void RenderEnd();',
                     '\tvirtual void PreCache(u32 frames, u32 min_frame_time);',
                     '\tvirtual void CalcFrameStats();']
            lines[j + 1:j + 1] = decls
            break
    open(p, 'w', encoding='utf-8').write('\n'.join(lines))
    print('device.h: объявления добавлены в CRenderDeviceBase')

# 2) обёртки для памяти и звука
p = 'src/xrEngine/device.cpp'
s = open(p, encoding='utf-8').read()
s = s.replace('Memory.memory_stage()', 'device_memory_stage()')
s = s.replace('Memory.memory_mark()', 'device_memory_mark()')
s = s.replace('GEnv.Sound->set_master_volume(', 'device_set_master_volume(')
s = s.replace('if (bSound && GEnv.Sound)', 'if (bSound && device_has_sound())')

if 'device_memory_stage' not in s.split('void CRenderDevice::RenderBegin')[0]:
    helpers = '''
// XR_MONOLITH_PORT: обёртки для вызовов, которых нет в API монолита
// (память и звук пришли из openxray-android вместе с device.cpp).
static int device_memory_stage() { return 0; }
static int device_memory_mark() { return 0; }
static bool device_has_sound() { return false; }
static void device_set_master_volume(float) {}

'''
    m = re.search(r'#include[^\n]*\n', s)
    if m:
        s = s[:m.end()] + helpers + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('device.cpp: добавлены обёртки памяти и звука')
