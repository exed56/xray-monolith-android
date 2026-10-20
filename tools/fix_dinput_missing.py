"""Добавляет недостающие коды клавиш DirectInput (по именам из imgui_helper.h).

imgui_helper.h (из openxray) использует имена вроде DIK_BACKSPACE,
DIK_CAPSLOCK, DIK_PGUP/DIK_PGDN и клавиши-операторы numpad. В заглушке
src/Common/compat/dinput.h их не было.

Значения — как в настоящем DirectInput 8; клавиши-операторы numpad, физически
совпадающие с цифровыми, получают уникальные коды (для порта несущественно:
ввод разбирает SDL2).

Запуск:  python3 tools/fix_dinput_missing.py
"""
import re

HDR = 'src/Common/compat/dinput.h'

# реальные значения DirectInput 8
REAL = {
    'DIK_BACKSPACE': '0x0E',
    'DIK_CAPSLOCK': '0x3A',
    'DIK_PGUP': '0x21',
    'DIK_PGDN': '0x22',
    'DIK_NUMPADENTER': '0x9C',
    'DIK_NUMPADPERIOD': '0x53',
    'DIK_NUMPADEQUALS': '0x8C',
    'DIK_NUMPADCOMMA': '0x7E',
    'DIK_NUMPADPLUS': '0x56',
    # синтетические — чтобы не совпадать с цифровыми клавишами numpad
    'DIK_NUMPADMINUS': '0xE2',
    'DIK_NUMPADSTAR': '0xE1',
    'DIK_NUMPADSLASH': '0xE0',
    'DIK_UNLABELED': '0xE3',
}

s = open(HDR, encoding='utf-8').read()
add = ''
for name, value in REAL.items():
    if re.search(r'^#define\s+%s\b' % name, s, re.M):
        continue
    add += '#define %-24s %s\n' % (name, value)

if add:
    s = s.rstrip('\n') + '\n\n// XR_MONOLITH_PORT: коды, которых не было в заглушке,\n' \
                      '// но они используются в imgui_helper.h.\n' + add
    open(HDR, 'w', encoding='utf-8').write(s)
    print('dinput.h: добавлено кодов: %d' % len([l for l in add.split('\n') if l.strip()]))
else:
    print('все коды уже есть')
