"""Переносит объявление vid_mode_token из xrAPI.h в MonitorList.h.

xrAPI.h включается очень рано (из xrParticles и др.), и подключение
xrCore/vector.h оттуда ломает порядок инициализации макросов
(XRCORE_API). Поэтому объявление vid_mode_token переносится в
xrEngine/MonitorList.h — там, где оно и используется.

Запуск:  python3 tools/fix_vid_mode_token_decl.py
"""
import re

# 1) убираем объявление и добавленные include из xrAPI.h
p = 'src/Include/xrAPI/xrAPI.h'
s = open(p, encoding='utf-8').read()
s = s.replace('#include "../../xrCore/_types.h"\n#include "../../xrCore/vector.h"\n', '')
s = re.sub(r'\n// XR_MONOLITH_PORT: тип приведён к определению в Device_mode\.cpp —\n'
           r'// это карта «монитор → список режимов»\.\n'
           r'extern XRAPI_API xr_map<u32, xr_vector<xr_token>> vid_mode_token;\n', '\n', s)
open(p, 'w', encoding='utf-8').write(s)
print('xrAPI.h: объявление vid_mode_token убрано')

# 2) объявляем его в MonitorList.h
p = 'src/xrEngine/MonitorList.h'
s = open(p, encoding='utf-8').read()
if 'vid_mode_token' not in s:
    anchor = 'ENGINE_API extern xr_vector<xr_token> vid_monitor_token;'
    s = s.replace(anchor, anchor + '''

// XR_MONOLITH_PORT: тип приведён к определению в Device_mode.cpp —
// это карта «монитор → список режимов».
ENGINE_API extern xr_map<u32, xr_vector<xr_token>> vid_mode_token;''', 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('MonitorList.h: объявлено vid_mode_token')
else:
    print('vid_mode_token уже объявлен')
