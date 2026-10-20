"""Разовые правки: ik-файлы и макрос DECLARE_SCRIPT_REGISTER_FUNCTION."""
import glob
import re

# 1) ik: нужен xrCore/vector.h (_abs, angle_normalize), а не _std_extensions.h
for p in ('src/xrGame/ik/aint.h', 'src/xrGame/ik/aint.cxx', 'src/xrGame/ik/eqn.cxx'):
    s = open(p, encoding='utf-8').read()
    s = s.replace('#include "../../xrCore/_std_extensions.h"\n', '')
    if '../../xrCore/vector.h' not in s:
        idx = s.find('*/')
        if idx >= 0:
            idx += 2
        else:
            m = re.search(r'#pragma once', s)
            idx = m.end() if m else 0
        s = s[:idx] + '\n#include "../../xrCore/vector.h"\n' + s[idx:]
    open(p, 'w', encoding='utf-8').write(s)
    print('ik: vector.h ->', p)

# 2) DECLARE_SCRIPT_REGISTER_FUNCTION без скобок (макрос уже содержит ';')
n = 0
for p in glob.glob('src/xrGame/*.h') + glob.glob('src/xrServerEntities/*.h'):
    s = open(p, encoding='utf-8').read()
    s2 = s.replace('DECLARE_SCRIPT_REGISTER_FUNCTION();', 'DECLARE_SCRIPT_REGISTER_FUNCTION')
    if s2 != s:
        open(p, 'w', encoding='utf-8').write(s2)
        n += 1
print('файлов с DECLARE_SCRIPT_REGISTER_FUNCTION:', n)
