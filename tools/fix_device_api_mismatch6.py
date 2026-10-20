"""Последние правки device.cpp: обёртки памяти и статистика кадра.

- device_memory_stage() должна возвращать строку (вызывается .c_str()).
- CalcFrameStats в монолите оперирует другими полями (stats,
  fTimeDeltaReal) — реализацию openxray-android заменяем на простую,
  совместимую с монолитом.

Запуск:  python3 tools/fix_device_api_mismatch6.py
"""
import re

p = 'src/xrEngine/device.cpp'
s = open(p, encoding='utf-8').read()

s = s.replace('static int device_memory_stage() { return 0; }',
              'static string64 device_memory_stage() { return "unknown"; }')
s = s.replace('static int device_memory_mark() { return 0; }',
              'static int device_memory_mark() { return 0; }')

# CalcFrameStats: используем поля монолита
m = re.search(r'void CRenderDevice::CalcFrameStats\(\)\s*\{(.*?)\n\}', s, re.S)
if m:
    body = '''{
    // XR_MONOLITH_PORT: реализация из openxray-android опирается на поля
    // stats/fTimeDeltaReal, которых нет в API монолита. Считаем время кадра
    // по таймеру устройства.
    fTimeDeltaReal = fTimeDelta;
    fTimeGlobalReal = fTimeGlobal;
}'''
    s = s[:m.start()] + body + s[m.end():]

open(p, 'w', encoding='utf-8').write(s)
print('device.cpp: обёртки и статистика кадра исправлены')
