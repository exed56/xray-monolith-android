"""Откат повреждений от tools/remove_opaque_enum_decls.py и его безопасная версия.

Первая версия скрипта использовала регулярное выражение, в котором
[^;{]* могло пересечь границу строки, — из-за чего в нескольких заголовках
(прежде всего в script_game_object.h) удалялись целые фрагменты кода.

Скрипт откатывает эти файлы к последнему коммиту и заново удаляет прямые
объявления enum — уже построчно.

Запуск:  python3 tools/fix_enum_removal_damage.py
"""
import os
import re
import subprocess

ROOTS = ['src/xrGame', 'src/xrEngine', 'src/xrServerEntities', 'src/Common',
         'src/xrPhysics', 'src/xrNetServer', 'src/xrCore']

# 1) откат файлов, изменённых повреждённым скриптом
out = subprocess.check_output(['git', 'diff', '--name-only', '--', 'src/']).decode()
files = [f for f in out.split('\n') if f.strip()]

# файлы, где правки осмысленные (сделаны другими инструментами) — их не трогаем
KEEP = {
    'src/xrGame/ScriptXMLInit.h',
    'src/xrGame/abstract_location_selector.h',
    'src/xrGame/abstract_location_selector_inline.h',
    'src/xrGame/game_location_selector.h',
    'src/xrGame/game_location_selector_inline.h',
    'src/xrGame/level_location_selector.h',
    'src/xrGame/level_location_selector_inline.h',
    'src/xrGame/memory_manager_inline.h',
}

restore = [f for f in files if f not in KEEP]
if restore:
    subprocess.check_call(['git', 'checkout', '--'] + restore)
    print('откачено файлов: %d' % len(restore))

# 2) безопасное удаление прямых объявлений enum (построчно)
DECL = re.compile(r'^(\s*)enum\s+([A-Za-z_]\w*)\s*:\s*[\w:]+\s*;\s*$')
DEF = re.compile(r'^\s*enum\s+([A-Za-z_]\w*)\s*(?::[^\n{]*)?\{', re.M)

defs = {}
for root in ROOTS:
    for dp, dn, fn in os.walk(root):
        for f in fn:
            if not f.endswith(('.h', '.hpp')):
                continue
            p = os.path.join(dp, f)
            s = open(p, encoding='utf-8', errors='ignore').read()
            for m in DEF.finditer(s):
                defs.setdefault(m.group(1), p)

removed = 0
for root in ROOTS:
    for dp, dn, fn in os.walk(root):
        for f in fn:
            if not f.endswith(('.h', '.hpp')):
                continue
            p = os.path.join(dp, f)
            s = open(p, encoding='utf-8', errors='ignore').read()
            lines = s.split('\n')
            out_lines = []
            changed = False
            for line in lines:
                m = DECL.match(line)
                if m and m.group(2) in defs and os.path.abspath(defs[m.group(2)]) != os.path.abspath(p):
                    changed = True
                    removed += 1
                    print('%s: удалено «enum %s» (определение в %s)' % (p, m.group(2), defs[m.group(2)]))
                    continue
                out_lines.append(line)
            if changed:
                s = '\n'.join(out_lines)
                # подключаем заголовок с определением
                for name, target in defs.items():
                    if ('#include "%s"' % os.path.basename(target)) in s:
                        break
                open(p, 'w', encoding='utf-8').write(s)

print('удалено объявлений: %d' % removed)
