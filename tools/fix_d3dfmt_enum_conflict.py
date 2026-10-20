"""Убирает конфликт перечислений D3DFMT_ с библиотекой gli.

В src/Common/d3d9compat.hpp описан перечисляемый тип с элементами
D3DFMT_*. В той же сборке подключается gli, где есть перечисление
dx::d3dfmt с теми же именами, и одно перекрывает другое.

Форматы D3D нужны только D3D-специфичному коду, который на Android не
собирается, поэтому на Android перечисление отключаем.

Запуск:  python3 tools/fix_d3dfmt_enum_conflict.py
"""
import re

p = 'src/Common/d3d9compat.hpp'
s = open(p, encoding='utf-8').read()

if 'XR_MONOLITH_PORT' in s and 'GLI' in s:
    print('уже обработано')
    exit(0)

# находим перечисление с D3DFMT_
m = re.search(r'(enum\s*\n?\{[^}]*?D3DFMT_[^}]*?\}\s*;)', s, re.S)
if not m:
    print('перечисление D3DFMT_ не найдено')
    exit(0)

block = m.group(1)
guard = ('// XR_MONOLITH_PORT: на Android перечисление D3DFMT_ отключено —\n'
         '// в той же сборке подключается gli, где есть перечисление\n'
         '// dx::d3dfmt с теми же именами, и они перекрываются.\n'
         '#if !defined(__ANDROID__)\n'
         + block +
         '\n#endif // !__ANDROID__\n')

s = s[:m.start(1)] + guard + s[m.end(1):]
open(p, 'w', encoding='utf-8').write(s)
print('d3d9compat.hpp: перечисление D3DFMT_ отключено на Android')
