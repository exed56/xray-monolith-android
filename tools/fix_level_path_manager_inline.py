"""level_path_manager_inline.h: include объявляющего заголовка и this->.

Проблемы:
  1) файл подключается напрямую из нескольких мест, и базовый класс
     CBasePathManager к этому моменту ещё не объявлен — нужен include
     объявляющего заголовка (level_path_manager.h подключает этот файл в
     конце, поэтому цикла не возникает);
  2) обращения к членам зависимого базового класса требуют this->.

Запуск:  python3 tools/fix_level_path_manager_inline.py
"""
import re

MEMBERS = ['m_graph', 'm_evaluator', 'm_current_index', 'm_intermediate_index',
           'm_dest_vertex_id', 'm_actuality', 'm_failed', 'm_path', 'm_object',
           'm_failed_start_vertex_id']

p = 'src/xrGame/level_path_manager_inline.h'
s = open(p, encoding='utf-8').read()

if '#include "level_path_manager.h"' not in s:
    s = s.replace('#include "../xrCore/profiler.h"\n',
                  '#include "../xrCore/profiler.h"\n#include "level_path_manager.h"\n', 1)

lines = s.split('\n')
out = []
for l in lines:
    # строки-сигнатуры функций не трогаем
    if re.search(r'\)\s*(const)?\s*$', l) and re.search(r'\b(IC|void|bool|u32|float)\b', l) \
            and '=' not in l:
        out.append(l)
        continue
    for m in MEMBERS:
        l = re.sub(r'(?<![\w.:>])%s\b' % re.escape(m), 'this->%s' % m, l)
    out.append(l)
s = '\n'.join(out)

open(p, 'w', encoding='utf-8').write(s)
print('level_path_manager_inline.h: исправлен')
