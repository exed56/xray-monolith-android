"""Превращает макросы D3DFMT_* в константы (конфликт с gli).

Библиотека gli описывает форматы D3D перечислением `dx::d3dfmt` с
элементами D3DFMT_*. Заглушка src/Common/compat/d3d9.h определяет те же
имена макросами — при совместной компиляции gli макрос «съедает» элемент
перечисления, и код не собирается.

Решение: макросы D3DFMT_* заменяем на constexpr-константы — имена
совпадают, но области действия разные (макрос виден везде, константа
только в своём пространстве имён).

Запуск:  python3 tools/fix_d3dfmt_macros.py
"""
import re

p = 'src/Common/compat/d3d9.h'
s = open(p, encoding='utf-8').read()

# собираем пары (имя, значение)
defs = re.findall(r'^#define\s+(D3DFMT_\w+)\s+(\S+)\s*$', s, re.M)
if not defs:
    print('макросы D3DFMT_* не найдены')
else:
    block = ('// XR_MONOLITH_PORT: макросы D3DFMT_* заменены константами —\n'
             '// в gli такие же имена у элементов перечисления dx::d3dfmt,\n'
             '// и макрос ломает его разбор. Константы в глобальной области\n'
             '// видимости: имена совпадают, но область действия другая.\n')
    for name, value in defs:
        block += 'constexpr int %s = %s;\n' % (name, value)

    # убираем исходные макросы
    s = re.sub(r'^#define\s+D3DFMT_\w+\s+\S+\s*$', '', s, flags=re.M)

    # вставляем блок констант после #pragma once / первого include
    m = re.search(r'#pragma once\n|#ifndef[^\n]*\n#define[^\n]*\n', s)
    if m:
        s = s[:m.end()] + '\n' + block + s[m.end():]
    else:
        s = block + s

    open(p, 'w', encoding='utf-8').write(s)
    print('d3d9.h: %d макросов D3DFMT_* заменены константами' % len(defs))
