"""Удаляет все дублирующиеся объявления методов интерфейса рендера.

Скрипт находит в src/xrEngine/Render.h объявления методов, встречающиеся
дважды, и оставляет только последнее (вариант с реализацией «по умолчанию»).

Запуск:  python3 tools/fix_render_dupes2.py
"""
import re

P = 'src/xrEngine/Render.h'

# методы, у которых в классе есть и «чисто виртуальное» объявление
# (из исходного monolith), и вариант с реализацией (добавленный при слиянии
# интерфейсов с openxray)
NAMES = ['Statistics', 'glow_destroy', 'light_destroy', 'ExportParticles',
         'ImportParticles', 'GetSunPosition', 'GetSunColor', 'GetSunIntensity',
         'IsSun', 'TakeScreenshot', 'ScreenshotAsyncBegin', 'ScreenshotAsyncEnd',
         'active_phase', 'detectSector', 'getTarget', 'get_HUD', 'get_generation',
         'memory_usage', 'models_Exists', 'models_PrefetchOne', 'rmFar', 'rmNormal',
         'set_CamAttached', 'set_HUD', 'set_Invisible', 'set_Object', 'set_Transform']

DECL = re.compile(
    r'[ \t]*virtual[^\n;{]*?\b(%s)\s*\([^;{]*\)[^;{]*'
    r'(?:\{[^{}]*\})?(?:[^;{]*;)?[ \t]*(?://[^\n]*)?[ \t]*\n' % '|'.join(NAMES))

s = open(P, encoding='utf-8').read()
removed = 0
while True:
    hits = list(DECL.finditer(s))
    seen = {}
    for m in hits:
        seen.setdefault(m.group(1), []).append(m)
    dup = None
    for name, ms in seen.items():
        if len(ms) > 1:
            dup = ms
            break
    if not dup:
        break
    # оставляем последнее вхождение, удаляем предыдущие
    for m in dup[:-1]:
        s = s[:m.start()] + s[m.end():]
        removed += 1

open(P, 'w', encoding='utf-8').write(s)
print('удалено дублирующихся объявлений: %d' % removed)
