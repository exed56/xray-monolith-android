"""Порядок include-путей: реальный gli должен быть раньше копии из примеров optick.

В дереве есть старая копия gli внутри примеров optick
(src/3rd party/optick-git/samples/WindowsVulkan/gli). Каталог src/3rd party
в include-путях идёт раньше Externals/gli, поэтому подключается именно она —
старая версия, которая не собирается clang'ом (неявные int→enum в таблице
форматов).

Решение: на уровне корневого CMakeLists добавляем Externals/gli и
Externals/gli/external ПЕРЕД src/3rd party.

Запуск:  python3 tools/fix_gli_include_order.py
"""
p = 'CMakeLists.txt'
s = open(p, encoding='utf-8').read()

BLOCK = '''# XR_MONOLITH_PORT: в дереве есть старая копия gli в примерах optick
# (src/3rd party/optick-git/samples/WindowsVulkan/gli). Каталог src/3rd party
# в include-путях идёт раньше Externals/gli, и подключается именно старая
# копия — она не собирается clang'ом (неявные int->enum в таблице
# форматов). Поэтому пути к gli задаём раньше src/3rd party.
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/Externals/gli")
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/Externals/gli/external")

'''

anchor = 'include_directories("${CMAKE_CURRENT_SOURCE_DIR}/src/3rd party")\n'
if 'Externals/gli/external' in s and s.find('Externals/gli/external') < s.find('src/3rd party'):
    print('порядок уже верный')
elif anchor in s:
    s = s.replace(anchor, BLOCK + anchor, 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('CMakeLists.txt: пути к gli перенесены выше src/3rd party')
else:
    print('якорь не найден')
