"""Убирает макросы, конфликтующие с библиотекой gli.

Заглушка src/Common/compat/d3d9.h определяет D3D-константы макросами.
Некоторые имена (D3DFormat, DDPixelFormat, DXGIFormat, D3DFMT_*, DDPF_*,
DXGI_FORMAT_*) совпадают с именами членов в gli/gli/dx.hpp — макрос
подставляется прямо в текст и ломает разбор.

Решение: переводим эти макросы в constexpr-константы (имена те же, область
действия — файл, а не весь TU).

Запуск:  python3 tools/fix_d3d9_gli_macro_conflicts.py
"""
import re

PREFIXES = ('D3DFMT_', 'DDPF_', 'DXGI_FORMAT_', 'D3D10_RESOURCE_',
            'DDSCAPS2_', 'D3DUSAGE_')
EXACT = ('D3DFormat', 'DDPixelFormat', 'DXGIFormat', 'D3DPool')

p = 'src/Common/compat/d3d9.h'
s = open(p, encoding='utf-8').read()

pat = re.compile(r'^#define\s+([A-Za-z_]\w*)([ \t]+)(.+?)\s*$', re.M)

names = []
for m in pat.finditer(s):
    name = m.group(1)
    if name.startswith(PREFIXES) or name in EXACT:
        names.append((name, m.group(3).strip()))

if not names:
    print('конфликтующих макросов не найдено')
    raise SystemExit(0)

# выкидываем определения и добавляем константы
s = pat.sub(lambda m: '' if (m.group(1).startswith(PREFIXES) or m.group(1) in EXACT)
             else m.group(0), s)

block = ('// XR_MONOLITH_PORT: константы D3D, которые раньше были макросами.\n'
         '// Макросы конфликтуют с библиотекой gli (там есть члены с теми же\n'
         '// именами: D3DFormat, DDPixelFormat, DXGIFormat, D3DFMT_* и т.д.).\n'
         '// Константы дают те же значения, но не подставляются в текст.\n')
for name, value in names:
    if not value:
        continue
    block += 'constexpr int %s = %s;\n' % (name, value)

m = re.search(r'#pragma once\n|#ifndef[^\n]*\n#define[^\n]*\n', s)
if m:
    s = s[:m.end()] + '\n' + block + s[m.end():]
else:
    s = block + s

open(p, 'w', encoding='utf-8').write(s)
print('d3d9.h: %d макросов заменены константами' % len(names))
