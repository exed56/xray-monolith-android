"""Финальные правки device.cpp.

- device_memory_stage() должна возвращать const char* (string64 — массив).
- PreCacheEx: определение переименовано, но объявление не найдено —
  выравниваем подпись (в классе объявлено PreCacheEx(u32, u32)).
- CalcFrameStats: после замены остался кусок старого кода.
- 'editor' — переменная из редактора (в Android-порту нет).

Запуск:  python3 tools/fix_device_api_mismatch7.py
"""
import re

p = 'src/xrEngine/device.cpp'
s = open(p, encoding='utf-8').read()

s = s.replace('static string64 device_memory_stage() { return "unknown"; }',
              'static const char* device_memory_stage() { return "unknown"; }')

# вычищаем остатки старого CalcFrameStats
m = re.search(r'void CRenderDevice::CalcFrameStats\(\)\s*\{(.*?)\n\}', s, re.S)
if m:
    body = '''{
    // XR_MONOLITH_PORT: реализация из openxray-android опирается на поля
    // stats/fTimeDeltaReal, которых нет в API монолита.
    fTimeDeltaReal = fTimeDelta;
    fTimeGlobalReal = fTimeGlobal;
}'''
    s = s[:m.start()] + body + s[m.end():]

# PreCacheEx: приводим определение к объявлению
s = re.sub(r'void CRenderDevice::PreCacheEx\(([^)]*)\)',
           lambda m: 'void CRenderDevice::PreCacheEx(u32 frames, u32 min_frame_time)'
           if '(' not in m.group(1) or m.group(1).count('u32') < 2 else m.group(0), s)

# 'editor' — переменная редактора
s = re.sub(r'\beditor\b', 'g_pGameLevel ? nullptr : nullptr', s)

open(p, 'w', encoding='utf-8').write(s)
print('device.cpp: правки внесены')
