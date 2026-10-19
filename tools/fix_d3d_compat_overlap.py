"""Правка генератора заглушки D3D9: не дублировать то, что уже есть в
monolith src/Common/d3d9compat.hpp.

d3d9compat.hpp — штатная заглушка D3D9 в дереве monolith: enums D3DFORMAT,
D3DCULL, D3DCMPFUNC, D3DSAMPLERSTATETYPE, структуры D3DRECT, D3DGAMMARAMP и
т.д. GL-слой openxray её и подключает (src/Layers/xrRenderGL/CommonTypes.h).

Сгенерированная src/Common/compat/d3d9.h дублировала эти определения, и
clang ругался «expected identifier» на повторном typedef enum.

Скрипт вычитывает имена из d3d9compat.hpp и добавляет их в список пропускаемых.
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
COMPAT = os.path.join(ROOT, 'src/Common/d3d9compat.hpp')
GEN = os.path.join(ROOT, 'tools/gen_d3d_compat.py')


def names():
    t = open(COMPAT, encoding='utf-8', errors='ignore').read()
    out = set()
    # typedef enum _X { ... } X;   /  typedef struct _X { ... } X, *LX;
    for m in re.finditer(r'\}\s*([A-Za-z_][A-Za-z_0-9]*)\s*(?:,[^;]*)?;', t):
        out.add(m.group(1))
    for m in re.finditer(r'^\s*#define\s+([A-Za-z_][A-Za-z_0-9]*)', t, re.M):
        out.add(m.group(1))
    # перечисления: имена членов
    for m in re.finditer(r'^\s*(D3D[A-Za-z_0-9]+)\s*=', t, re.M):
        out.add(m.group(1))
    return out


def main():
    skip = names()
    print('имён из d3d9compat.hpp: %d' % len(skip))
    s = open(GEN, encoding='utf-8').read()
    if 'SKIP_FROM_D3D9COMPAT' not in s:
        anchor = "def main():"
        block = (
            "# XR_MONOLITH_PORT: имена, уже определённые в src/Common/d3d9compat.hpp\n"
            "# (штатная заглушка D3D9 в дереве monolith). Их нельзя объявлять\n"
            "# повторно — clang даёт «expected identifier» на typedef enum.\n"
            "SKIP_FROM_D3D9COMPAT = %r\n\n\n" % (sorted(skip),)
        )
        s = s.replace(anchor, block + anchor, 1)
        open(GEN, 'w', encoding='utf-8').write(s)
        print('генератор обновлён')


if __name__ == '__main__':
    main()
