"""Исключает вариант физики tri-colliderknoopc и чинит пару include'ов.

- src/xrPhysics/tri-colliderknoopc — вариант коллайдера для Windows
  (в монолите он тоже не собирался: там используется GMLibrary(), которого
  нет в движке). Исключаем каталог из сборки на Android.
- object_factory_register.cpp: ../xrGame/level.h -> ../xrGame/Level.h
  (в Linux регистр значим).
- xrServer_Object_Base.cpp: используется ini_reader — в openxray его нет,
  нужен IReader.

Запуск:  python3 tools/fix_physics_knoopc_and_includes.py
"""
import os
import re

# 1) tri-colliderknoopc
p = 'src/xrPhysics/CMakeLists.txt'
s = open(p, encoding='utf-8').read()
if 'knoopc' in s and 'FILTER XRPHYSICS_SOURCES EXCLUDE REGEX "knoopc"' not in s:
    anchor = 'add_library('
    idx = s.find(anchor)
    if idx > 0:
        block = ('# XR_MONOLITH_PORT: вариант коллайдера для Windows. В монолите он\n'
                 '# тоже не собирался (использует GMLibrary(), которого нет в движке),\n'
                 '# поэтому на Android исключаем.\n'
                 'list(FILTER XRPHYSICS_SOURCES EXCLUDE REGEX "knoopc")\n'
                 'list(FILTER XRPHYSICS_HEADERS EXCLUDE REGEX "knoopc")\n\n')
        s = s[:idx] + block + s[idx:]
        open(p, 'w', encoding='utf-8').write(s)
        print('xrPhysics/CMakeLists.txt: knoopc исключён')
    else:
        print('не найдено место для фильтра')
else:
    print('knoopc уже исключён или не найден')

# 2) регистр в include
p = 'src/xrServerEntities/object_factory_register.cpp'
s = open(p, encoding='utf-8').read()
s2 = s.replace('#include "../xrGame/level.h"', '#include "../xrGame/Level.h"')
if s2 != s:
    open(p, 'w', encoding='utf-8').write(s2)
    print('object_factory_register.cpp: level.h -> Level.h')

# 3) ini_reader -> IReader
p = 'src/xrServerEntities/xrServer_Object_Base.cpp'
s = open(p, encoding='utf-8').read()
s2 = s.replace('IReader ini_reader(', 'IReader reader(')
if s2 != s:
    s2 = s2.replace('&ini_reader,', '&reader,')
    open(p, 'w', encoding='utf-8').write(s2)
    print('xrServer_Object_Base.cpp: ini_reader -> reader')
