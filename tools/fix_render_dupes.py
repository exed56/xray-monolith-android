"""Убирает дубли объявлений методов рендера.

Интерфейс рендера собран слиянием: часть методов пришла из исходного
monolith (чисто виртуальные), часть добавлена как реализации «по умолчанию»
(для методов, которых нет в GL-реализации openxray). Одноимённые методы
объявлены дважды — компилятор ругается «class member cannot be redeclared».

Скрипт удаляет исходные (чисто виртуальные) объявления, оставляя варианты
с реализацией.
"""
import re

P = 'src/xrEngine/Render.h'

NAMES = ['Statistics', 'glow_destroy', 'light_destroy', 'ExportParticles',
         'ImportParticles', 'GetSunPosition', 'GetSunColor', 'GetSunIntensity',
         'IsSun', 'TakeScreenshot', 'ScreenshotAsyncBegin', 'ScreenshotAsyncEnd',
         'active_phase', 'detectSector', 'getTarget', 'get_HUD', 'get_generation',
         'memory_usage', 'models_Exists', 'models_PrefetchOne', 'rmFar', 'rmNormal',
         'set_CamAttached', 'set_HUD', 'set_Invisible', 'set_Object', 'set_Transform']


def main():
    s = open(P, encoding='utf-8').read()
    # границы класса IRender
    m = re.search(r'class ENGINE_API IRender\b', s)
    j = s.find('{', m.start())
    depth = 0
    k = j
    while k < len(s):
        if s[k] == '{':
            depth += 1
        elif s[k] == '}':
            depth -= 1
            if depth == 0:
                break
        k += 1
    body = s[j:k]
    tail = s[k:]

    removed = 0
    for name in NAMES:
        # ищем объявление метода: virtual ... name( ... ) [= 0] ;
        # объявление может быть и с телом: virtual void f(...) { };
        pat = re.compile(
            r'[ \t]*virtual[^\n;{]*\b%s\s*\([^;{]*\)[^;{]*'
            r'(?:\{[^{}]*\})?[^;{]*;[ \t]*\n' % re.escape(name))
        mm = pat.search(body)
        if not mm:
            continue
        # не трогаем блок с реализацией (он идёт после маркера XR_MONOLITH_PORT)
        impl_marker = body.find('XR_MONOLITH_PORT: методы, добавленные в Anomaly-движке')
        if impl_marker >= 0 and mm.start() > impl_marker:
            continue
        body = body[:mm.start()] + body[mm.end():]
        removed += 1

    open(P, 'w', encoding='utf-8').write(s[:j] + body + tail)
    print('удалено дублирующихся объявлений: %d' % removed)


if __name__ == '__main__':
    main()
