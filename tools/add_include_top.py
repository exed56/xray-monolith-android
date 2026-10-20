"""Добавляет include в начало файла (после #pragma once или первого #include).

Запуск:  python3 tools/add_include_top.py <файл> <заголовок> [...]
"""
import os
import re
import sys


def fix_broken(text):
    """Чинит включения, слипшиеся со следующей строкой."""
    return re.sub(r'(#include\s*"[^"]+")(?=#)', r'\1\n', text)


def add_include(path, inc):
    if not os.path.exists(path):
        return False
    s = open(path, encoding='utf-8', errors='ignore').read()
    s = fix_broken(s)
    if inc in s:
        open(path, 'w', encoding='utf-8').write(s)
        return False
    m = re.search(r'#pragma once', s)
    if m:
        pos = m.end()
    else:
        m = re.search(r'#include[^\n]*\n', s)
        if not m:
            return False
        pos = m.end()
    s = s[:pos] + '#include "%s"\n' % inc + s[pos:]
    open(path, 'w', encoding='utf-8').write(s)
    return True


if __name__ == '__main__':
    args = sys.argv[1:]
    if len(args) < 2:
        print('usage: add_include_top.py <file> <header> [<header> ...]')
        sys.exit(1)
    path = args[0]
    for inc in args[1:]:
        if add_include(path, inc):
            print('добавлено %s -> %s' % (inc, path))
