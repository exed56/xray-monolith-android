"""Чинит заглушку DirectInput: дубли и конфликтующие значения кодов клавиш.

В src/Common/compat/dinput.h клавиши numpad добавлялись вручную, из-за чего:
  * часть определений продублирована;
  * DIK_ADD/DIK_SUBTRACT/DIK_MULTIPLY получили те же значения, что и
    DIK_NUMPAD7/8/LMENU, и в switch-caseх возникали «duplicate case value».

Значения приведены к реальным DirectInput, конфликтующие с numpad
убираются (физически это те же клавиши).

Запуск:  python3 tools/fix_dinput_codes.py
"""
import re

p = 'src/Common/compat/dinput.h'
lines = open(p, encoding='utf-8').read().split('\n')

# 1) убираем дублирующиеся определения (первое вхождение побеждает)
seen = set()
out = []
for l in lines:
    m = re.match(r'^#define\s+(DIK_\w+)\s', l)
    if m:
        name = m.group(1)
        if name in seen:
            continue
        seen.add(name)
    out.append(l)
s = '\n'.join(out)

# 2) коды, физически совпадающие с клавишами numpad, — убираем
for name in ('DIK_ADD', 'DIK_SUBTRACT', 'DIK_DECIMAL'):
    s = re.sub(r'^#define\s+%s\s+\S+\s*$' % name, '', s, flags=re.M)

# 3) добавляем недостающие коды numpad
ADD = '''// XR_MONOLITH_PORT: коды клавиш цифрового блока, которых не было в
// заглушке (значения — как в DirectInput 8).
#ifndef DIK_NUMPADENTER
#define DIK_NUMPADENTER    0x9C
#endif
#ifndef DIK_NUMPADPERIOD
#define DIK_NUMPADPERIOD   0x53
#endif
#ifndef DIK_NUMPADEQUALS
#define DIK_NUMPADEQUALS   0x8C
#endif
#ifndef DIK_NUMPADPLUS
#define DIK_NUMPADPLUS     0x56
#endif
#ifndef DIK_NUMPADCOMMA
#define DIK_NUMPADCOMMA    0x7E
#endif
'''
if 'DIK_NUMPADPERIOD' not in s:
    s = s.rstrip('\n') + '\n' + ADD

open(p, 'w', encoding='utf-8').write(s)
print('dinput.h: коды клавиш приведены в порядок')
