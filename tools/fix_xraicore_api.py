"""Совместимость: макрос XRAICORE_API.

В openxray слой ИИ (xrAICore) — отдельная библиотека, и его классы
помечены макросом XRAICORE_API. В монолите всё собирается в один
libxrEngine.so, поэтому макрос просто объявляется пустым.

Запуск:  python3 tools/fix_xraicore_api.py
"""
import re

p = 'src/xrCore/xrCore.h'
s = open(p, encoding='utf-8').read()

BLOCK = ('// XR_MONOLITH_PORT: в openxray слой ИИ (xrAICore) — отдельная\n'
         '// библиотека. В монолите всё в одной, поэтому макрос пустой.\n'
         '#ifndef XRAICORE_API\n#define XRAICORE_API\n#endif\n')

# убираем прежнее (возможно, неверно расположенное) определение
s = re.sub(r'// XR_MONOLITH_PORT: в openxray слой ИИ \(xrAICore\).*?#endif\n', '', s,
           flags=re.S)

# ставим сразу после блока с XRCORE_API
m = re.search(r'#ifndef XRCORE_API\n.*?\n# endif\n#endif\n', s, flags=re.S)
if not m:
    print('не найден блок XRCORE_API')
else:
    s = s[:m.end()] + '\n' + BLOCK + s[m.end():]
    open(p, 'w', encoding='utf-8').write(s)
    print('xrCore.h: XRAICORE_API вынесен из блока XRCORE_API')
