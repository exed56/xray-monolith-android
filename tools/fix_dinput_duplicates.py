"""Устраняет дубли кодов клавиш в заглушке DirectInput.

В imgui_helper.h (код из openxray) в одном switch перечислены и цифровые
клавиши numpad (DIK_NUMPAD0..9), и клавиши-операторы numpad
(DIK_NUMPADMINUS, DIK_NUMPADSTAR, ...). В настоящем DirectInput часть
этих кодов совпадает (numpad-минус — это и numpad6), поэтому в switch
возникают «duplicate case value».

Для порта точные скан-коды не важны (ввод на Android разбирает SDL2), так
что конфликтующим именам назначаются уникальные синтетические значения.

Запуск:  python3 tools/fix_dinput_duplicates.py
"""
import re
import os

HDR = 'src/Common/compat/dinput.h'
USERS = ['src/xrEngine/imgui_helper.h']

# собираем значения из заглушки
s = open(HDR, encoding='utf-8').read()
values = dict(re.findall(r'^#define\s+(DIK_\w+)\s+(0x[0-9A-Fa-f]+|\d+)\s*$', s, re.M))

# имена, которые встречаются в switch-кейсах
used = set()
for u in USERS:
    if not os.path.exists(u):
        continue
    t = open(u, encoding='utf-8').read()
    used |= set(re.findall(r'case\s+(DIK_\w+)\s*:', t))

by_value = {}
for name in sorted(used):
    if name not in values:
        continue
    v = int(values[name], 0)
    by_value.setdefault(v, []).append(name)

# назначаем уникальные значения конфликтующим
next_free = 0xE0
changed = 0
for v, names in list(by_value.items()):
    if len(names) < 2:
        continue
    for name in names[1:]:
        while next_free in by_value:
            next_free += 1
        values[name] = hex(next_free)
        by_value[next_free] = [name]
        changed += 1

if changed:
    # переписываем определения
    def repl(m):
        name = m.group(1)
        if name in values and name in used:
            return '#define %-24s %s' % (name, values[name])
        return m.group(0)
    s = re.sub(r'^#define\s+(DIK_\w+)\s+(0x[0-9A-Fa-f]+|\d+)\s*$', repl, s, flags=re.M)
    open(HDR, 'w', encoding='utf-8').write(s)
    print('dinput.h: уникализировано кодов: %d' % changed)
else:
    print('конфликтов нет')
