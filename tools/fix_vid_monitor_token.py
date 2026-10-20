"""Приводит vid_monitor_token к одному типу.

MonitorList.h объявляет `extern xr_token* vid_monitor_token;`, а
Device_mode.cpp определяет `xr_vector<xr_token> vid_monitor_token;` и
работает с ним как с вектором. Тип объявления меняем на вектор (как в
определении), а в xr_ioc_cmd.cpp GetToken() отдаёт .data().

Запуск:  python3 tools/fix_vid_monitor_token.py
"""
p = 'src/xrEngine/MonitorList.h'
s = open(p, encoding='utf-8').read()
s = s.replace('''struct xr_token;

ENGINE_API extern xr_token* vid_monitor_token;''', '''struct xr_token;

// XR_MONOLITH_PORT: тип приведён к определению в Device_mode.cpp —
// vid_monitor_token это вектор токенов.
ENGINE_API extern xr_vector<xr_token> vid_monitor_token;''')
if '#include "xrCore/_vector.h"' not in s and '#include "../xrCore/_vector.h"' not in s:
    s = s.replace('#pragma once\n', '#pragma once\n\n#include "../xrCore/_vector.h"\n', 1)
open(p, 'w', encoding='utf-8').write(s)
print('MonitorList.h: тип vid_monitor_token — вектор')
