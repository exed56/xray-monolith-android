"""Снимает ограничение #ifdef DEBUG с IDebugRender.

Отладочный рендер в монолите используется и в обычной сборке (xrGame
обращается к IDebugRender безусловно), но интерфейс был описан внутри
#ifdef DEBUG — в release-сборке тип не существовал.

Запуск:  python3 tools/fix_debug_render_guard.py
"""
p = 'src/Include/xrRender/DebugRender.h'
s = open(p, encoding='utf-8').read()

# убираем внешний #ifdef DEBUG ... #endif (в файле он один — внешний)
if s.lstrip().startswith('#pragma once'):
    body = s
else:
    body = s

lines = s.split('\n')
out = []
removed_outer = False
for i, l in enumerate(lines):
    if l.strip() == '#ifdef DEBUG' and not removed_outer and i < 5:
        removed_outer = True
        continue
    out.append(l)
s = '\n'.join(out)

# убираем соответствующий закрывающий #endif (последний в файле)
idx = s.rfind('#endif // DEBUG')
if idx >= 0:
    s = s[:idx] + s[idx + len('#endif // DEBUG'):]

# внутренний блок #ifdef DEBUG ... #endif оставляем как есть
open(p, 'w', encoding='utf-8').write(s)
print('DebugRender.h: внешний #ifdef DEBUG снят')
