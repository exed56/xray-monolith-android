"""Чинит таблицу форматов в gli (core/dx.inl) для clang.

Сторонняя библиотека gli (в Externals/gli) писалась под MSVC:

  * в brace-initializer целое число не приводится неявно к enum (в MSVC
    можно, в clang — нет);
  * имена вида DXGI_FORMAT_RGBA4_UNORM_GLI есть в двух перечислениях
    (dxgi_format_dds и dxgi_format_gli) ⇒ неоднозначность.

Скрипт расставляет явные static_cast и уточняет принадлежность к
перечислению. Разбор строки учитывает вложенные скобки.

Запуск:  python3 tools/fix_gli_dx_table.py
"""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)

HPP = 'Externals/gli/gli/dx.hpp'
INL = 'Externals/gli/gli/core/dx.inl'

hpp = open(HPP, encoding='utf-8', errors='ignore').read()


def enum_members(name):
    m = re.search(r'enum\s+%s\s*\{(.*?)\};' % name, hpp, re.S)
    if not m:
        return set()
    body = re.sub(r'//[^\n]*', '', m.group(1))
    return set(re.findall(r'\b([A-Z][A-Z0-9_]*)\b', body))


ddpf = enum_members('ddpf')
d3dfmt = enum_members('d3dfmt')
dds = enum_members('dxgi_format_dds')
gli = enum_members('dxgi_format_gli')


def split_top(text):
    """Делит по запятым верхнего уровня (скобки учитываются)."""
    parts = []
    depth = 0
    cur = ''
    for ch in text:
        if ch in '([{':
            depth += 1
        elif ch in ')]}':
            depth -= 1
        if ch == ',' and depth == 0:
            parts.append(cur.strip())
            cur = ''
        else:
            cur += ch
    if cur.strip():
        parts.append(cur.strip())
    return parts


def fix_row(inner):
    parts = split_top(inner)
    if len(parts) != 4:
        return None
    a, b, c, d = parts
    if a and not a.startswith('static_cast') and a in ddpf:
        a = 'static_cast<dx::ddpf>(%s)' % a
    if b and not b.startswith('static_cast') and b in d3dfmt:
        b = 'static_cast<dx::d3dfmt>(%s)' % b
    if c and not c.startswith('dxgi_format'):
        # имена DXGI_FORMAT_*_GLI есть в обоих перечислениях — уточняем
        if c in gli:
            c = 'dxgi_format_gli::%s' % c
        elif c in dds:
            c = 'dxgi_format_dds::%s' % c
    return '{%s, %s, %s, %s}' % (a, b, c, d)


inl = open(INL, encoding='utf-8', errors='ignore').read()
lines = inl.split('\n')
changed = 0
for i, l in enumerate(lines):
    m = re.search(r'\{(.*)\}(,?)(\s*//.*)?$', l)
    if not m:
        continue
    row = fix_row(m.group(1))
    if row and row != m.group(0):
        lines[i] = l[:m.start()] + row + m.group(2) + (m.group(3) or '')
        changed += 1

out = '\n'.join(lines)
if out != inl:
    open(INL, 'w', encoding='utf-8').write(out)
    print('gli/core/dx.inl: исправлено строк таблицы: %d' % changed)
else:
    print('изменений не потребовалось')
