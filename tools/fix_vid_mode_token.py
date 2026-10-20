"""Тип vid_mode_token в xrAPI.h.

В xrAPI.h объявлен как `xr_token*`, а в Device_mode.cpp определён как
xr_map<u32, xr_vector<xr_token>> (список режимов по мониторам). Типы не
совпадали — код не собирался.

Приводим объявление к типу из определения.

Запуск:  python3 tools/fix_vid_mode_token.py
"""
p = 'src/Include/xrAPI/xrAPI.h'
s = open(p, encoding='utf-8').read()
old = 'extern XRAPI_API xr_token* vid_mode_token;'
new = ('// XR_MONOLITH_PORT: тип приведён к определению в Device_mode.cpp —\n'
       '// это карта «монитор → список режимов».\n'
       'extern XRAPI_API xr_map<u32, xr_vector<xr_token>> vid_mode_token;')
if old in s:
    s = s.replace(old, new, 1)
    if '#include "xrCore/_vector.h"' not in s and 'xr_map' not in s.split('vid_mode_token')[0][-500:]:
        s = s.replace('#pragma once', '#pragma once\n\n#include "xrCore/_vector.h"', 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('xrAPI.h: тип vid_mode_token приведён к карте')
else:
    print('объявление не найдено')
