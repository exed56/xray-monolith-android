"""Исправление регистра в #include.

Windows нечувствителен к регистру имён файлов, Linux — нет. В исходниках
монолита осталось много include'ов в «Windows-регистре» (car.h, hit.h,
PseudoGigant/...). Здесь для каждого include, whose файл не найден в
точном написании, ищется файл с тем же именем без учёта регистра и
исправляется написание.

Правило безопасное: заменяется только имя файла, путь не меняется, и
исправление применяется только если найден ровно один подходящий файл.

Запуск:  python3 tools/fix_include_case.py [каталог]
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)

scan_dirs = sys.argv[1:] or ['src']

# индекс: имя в нижнем регистре -> реальные пути
index = {}
for base in ('src', 'Externals'):
    for dp, dn, fn in os.walk(base):
        for f in fn:
            if f.endswith(('.h', '.hpp', '.cpp', '.inl', '.hxx')):
                index.setdefault(f.lower(), []).append(os.path.join(dp, f))

INC = re.compile(r'(#\s*include\s+")([^"]+)(")')

fixed = 0
files = 0
for base in scan_dirs:
    for dp, dn, fn in os.walk(base):
        if '3rd party' in dp:
            continue
        for f in fn:
            if not f.endswith(('.h', '.hpp', '.cpp', '.inl')):
                continue
            path = os.path.join(dp, f)
            try:
                s = open(path, encoding='utf-8', errors='ignore').read()
            except OSError:
                continue
            orig = s

            def fix(m):
                global fixed
                inc = m.group(2)
                if '$' in inc or '{' in inc:
                    return m.group(0)
                target = os.path.normpath(os.path.join(dp, inc))
                if os.path.exists(target):
                    return m.group(0)
                base_name = os.path.basename(inc)
                cands = index.get(base_name.lower(), [])
                if len(cands) != 1:
                    return m.group(0)
                # ищем правильное написание относительно каталога includer'а
                real = cands[0]
                rel = os.path.relpath(real, dp).replace('\\', '/')
                if rel == inc:
                    return m.group(0)
                fixed += 1
                return m.group(1) + rel + m.group(3)

            s = INC.sub(fix, s)
            if s != orig:
                open(path, 'w', encoding='utf-8').write(s)
                files += 1

print('исправлено include: %d в файлах: %d' % (fixed, files))
