"""this-> в менеджерах пути и устранение дубля xr_token.

- game_path_manager_inline.h: обращения к членам зависимого базового класса
  (CAbstractPathManager) требуют this->.
- xr_token определён дважды: в src/xrCore/xr_token.h (openxray) и в
  src/xrCore/_std_extensions.h (монолит). Оставляем версию из xr_token.h
  (с выравниванием под ARM), а в _std_extensions.h оставляем только
  объявление функций.

Запуск:  python3 tools/fix_path_manager_this_and_token.py
"""
import re

MEMBERS = ['m_object', 'dest_vertex_id', 'm_intermediate_index', 'path',
           'm_graph', 'm_evaluator', 'm_current_index', 'm_failed', 'm_actuality',
           'm_path', 'm_selected_vertex_id', 'm_last_query_time', 'm_query_interval',
           'm_restricted_object', 'm_failed_start_vertex_id', 'm_dest_vertex_id']

p = 'src/xrGame/game_path_manager_inline.h'
s = open(p, encoding='utf-8').read()
orig = s
lines = s.split('\n')
out = []
for l in lines:
    if re.search(r'\)\s*(const)?\s*$', l) and re.search(r'\b(IC|void|bool|u32|float)\b', l) \
            and '=' not in l:
        out.append(l)
        continue
    for m in MEMBERS:
        l = re.sub(r'(?<![\w.:>])%s\b' % re.escape(m), 'this->%s' % m, l)
    out.append(l)
s = '\n'.join(out)
if s != orig:
    open(p, 'w', encoding='utf-8').write(s)
    print('game_path_manager_inline.h: this-> добавлен')

# дубль xr_token
p = 'src/xrCore/_std_extensions.h'
s = open(p, encoding='utf-8').read()
old = '''// token type definition
struct XRCORE_API xr_token
{
	LPCSTR name;
	int id;
};'''
if old in s:
    s = s.replace(old, '''// XR_MONOLITH_PORT: тип xr_token определён в xrCore/xr_token.h (версия
// openxray с выравниванием под ARM). Здесь только объявления функций.
#include "xr_token.h"''', 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('_std_extensions.h: дубль xr_token убран')
else:
    print('дубль xr_token не найден (возможно, уже исправлен)')
