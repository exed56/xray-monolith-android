"""Пакет правок, убирающих первопричины ошибок компиляции на Android.

Собрано по результатам прогона сборки: каждая правка — конкретная ошибка
компилятора, а не массовая замена.

Запуск:  python3 tools/fix_batch_a.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)


def read(p):
    return open(p, encoding='utf-8', errors='ignore').read()


def write(p, s):
    open(p, 'w', encoding='utf-8').write(s)


def add_include(path, inc, comment=None):
    s = read(path)
    if inc in s:
        return False
    lines = s.split('\n')
    idx = None
    for i, l in enumerate(lines[:40]):
        if l.startswith('#include'):
            idx = i
    if idx is None:
        for i, l in enumerate(lines[:40]):
            if l.startswith('#pragma once'):
                idx = i
                break
    if idx is None:
        return False
    block = ''
    if comment:
        block = '// %s\n' % comment
    lines.insert(idx + 1, block + '#include "%s"' % inc)
    write(path, '\n'.join(lines))
    return True


done = []

# 1) FactoryPtr.h (openxray) обращается к GEnv.RenderFactory
if add_include('src/Include/xrRender/FactoryPtr.h', '../xrAPI/xrAPI.h',
               'XR_MONOLITH_PORT: макросы FACTORY_PTR_INSTANCIATE обращаются к '
               'GEnv.RenderFactory — глобальному окружению из xrAPI.'):
    done.append('FactoryPtr.h +xrAPI.h')

# 2) object_*.h — ISerializable живёт в object_interfaces.h
for f in ('object_saver.h', 'object_loader.h', 'object_cloner.h',
          'object_comparer.h', 'object_destroyer.h'):
    p = 'src/Common/' + f
    if os.path.exists(p) and add_include(p, 'object_interfaces.h',
                                         'XR_MONOLITH_PORT: ISerializable объявлен '
                                         'в object_interfaces.h.'):
        done.append('Common/%s +object_interfaces.h' % f)

# 3) src/xrCommon/*.h дублируют определения из src/xrCore/_stl_extensions.h
#    (xr_allocator, xr_stack, xr_vector, xr_map, ...). Оставляем одну
#    декларацию — в xrCore.
XR_COMMON = {
    'xr_allocator.h': ('xr_allocator', 'xr_allocator'),
    'xr_stack.h': ('xr_stack', 'xr_stack'),
    'xr_vector.h': ('xr_vector', 'xr_vector'),
    'xr_map.h': ('xr_map', 'xr_map'),
    'xr_set.h': ('xr_set', 'xr_set'),
    'xr_list.h': ('xr_list', 'xr_list'),
    'xr_array.h': ('xr_array', 'xr_array'),
    'xr_deque.h': ('xr_deque', 'xr_deque'),
    'xr_string.h': ('xr_string', 'xr_string'),
    'xr_unordered_map.h': ('xr_unordered_map', 'xr_unordered_map'),
}
for f, (sym, _) in XR_COMMON.items():
    p = 'src/xrCommon/' + f
    if not os.path.exists(p):
        continue
    s = read(p)
    if '#pragma once\n\n#include "../xrCore/_stl_extensions.h"' in s:
        continue
    # заменяем тело на прокси к xrCore
    head = ('#pragma once\n\n'
            '// XR_MONOLITH_PORT: %s определён в src/xrCore/_stl_extensions.h.\n'
            '// Здесь была вторая копия — clang ругался «redefinition of %s\n'
            '// as different kind of symbol».\n'
            '#include "../xrCore/_stl_extensions.h"\n' % (sym, sym))
    write(p, head)
    done.append('xrCommon/%s -> xrCore/_stl_extensions.h' % f)

# 4) Windows-only код (DllMain / LoadLibrary) — на Android его нет
for p in ('src/xrEngine/EngineAPI.cpp', 'src/xrXMLParser/xrXMLParser.cpp'):
    if not os.path.exists(p):
        continue
    s = read(p)
    if 'BOOL WINAPI DllMain' not in s and 'DllMain' not in s:
        continue
    m = re.search(r'\n[^\n]*DllMain[^\n]*\n\{', s)
    if not m:
        continue
    start = s.rfind('\n', 0, m.start()) + 1
    # находим конец функции: считаем скобки
    i = s.index('{', m.start())
    depth = 0
    k = i
    while k < len(s):
        if s[k] == '{':
            depth += 1
        elif s[k] == '}':
            depth -= 1
            if depth == 0:
                break
        k += 1
    end = k + 1
    body = s[start:end]
    guard = ('#ifdef _WIN32\n'
             '// XR_MONOLITH_PORT: DllMain — только для Windows. На Android\n'
             '// точка входа — SDL_main в libmain.so (src/xr_3da/main.cpp).\n'
             + body + '\n#endif\n')
    s = s[:start] + guard + s[end:]
    write(p, s)
    done.append('%s: DllMain под #ifdef _WIN32' % p)

print('применено правок: %d' % len(done))
for d in done:
    print('  ' + d)
