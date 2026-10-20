"""Убирает дублирование CRandom32.

Один и тот же генератор псевдослучайных чисел был описан в двух местах:
src/xrGame/random32.h (монолит) и src/xrCore/Math/Random32.hpp (openxray).
При обоих включениях — «redefinition of 'CRandom32'».

Оставляем версию из xrCore (её использует код openxray), а в
src/xrGame/random32.h оставляем обёртку.

Запуск:  python3 tools/fix_random32_duplicate.py
"""
p = 'src/xrGame/random32.h'
s = open(p, encoding='utf-8').read()

if 'Random32.hpp' in s:
    print('уже обёртка')
else:
    open(p, 'w', encoding='utf-8').write('''#pragma once

// XR_MONOLITH_PORT: реализация перенесена в src/xrCore/Math/Random32.hpp
// (там же версия из openxray). Здесь оставлена обёртка, иначе класс
// CRandom32 определялся дважды.

#include "../xrCore/Math/Random32.hpp"
''')
    print('random32.h: заменён обёрткой')
