"""Приводит регистр в директивах #include к фактическому имени файла.

Windows не различает регистр имён, Linux — различает. В дереве монолита
есть #include "xrmessages.h" (файл называется xrMessages.h) и подобное.

Скрипт обходит все исходники и заменяет имя в директиве на реальное
(сравнение без учёта регистра).

Запуск:  python3 tools/fix_include_case.py [каталог]
"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

SRC = 'src'
INCLUDE_RE = re.compile(r'(#include\s*)"([^"]+)"')

# каталоги, где ищем файл
SEARCH_DIRS = [
    'src', 'src/Common', 'src/xrCore', 'src/xrCDB', 'src/xrEngine', 'src/xrGame',
    'src/xrParticles', 'src/xrPhysics', 'src/xrServerEntities', 'src/xrSound',
    'src/xrNetServer', 'src/xrGame/ui', 'src/xrGame/ui/ui', 'src/Include',
    'src/Include/xrAPI', 'src/Include/xrRender', 'src/Layers/xrRender',
    'src/Layers/xrRenderGL', 'src/Layers/xrRenderPC_GL', 'src/Layers/xrRender_R2',
    'src/Layers/xrAPI', 'src/xrCommon', 'src/3rd party', 'src/3rd party/luabind',
    'src/3rd party/luajit-2/src', 'src/utils', 'sdk/include', 'Externals',
    'Externals/imgui', 'Externals/luabind', 'Externals/LuaJIT/src',
]


def case_insensitive_resolve(name, from_dir):
    """Ищет файл без учёта регистра и возвращает путь с правильным регистром."""
    cands = []
    if '/' in name or '\\' in name:
        cands.append(os.path.join(from_dir, name))
    else:
        cands.append(os.path.join(from_dir, name))
    for d in SEARCH_DIRS:
        cands.append(os.path.join(d, name))
    for c in cands:
        c = c.replace('\\', '/')
        if os.path.isfile(c):
            return c
        d = os.path.dirname(c)
        b = os.path.basename(c)
        if not os.path.isdir(d):
            continue
        try:
            entries = os.listdir(d)
        except OSError:
            continue
        for e in entries:
            if e.lower() == b.lower():
                return os.path.join(d, e)
    return None


def main():
    global total
    total = 0
    files = 0
    for dp, dn, fn in os.walk(SRC):
        dn[:] = [d for d in dn if d not in ('.git',)]
        for f in sorted(fn):
            if not f.endswith(('.cpp', '.h', '.hpp', '.inl')):
                continue
            p = os.path.join(dp, f)
            t = open(p, encoding='utf-8', errors='ignore').read()
            orig = t

            def repl(m):
                global total
                name = m.group(2)
                if name.startswith('<') or '://' in name:
                    return m.group(0)
                found = case_insensitive_resolve(name, dp)
                if not found:
                    return m.group(0)
                correct = os.path.relpath(found, dp).replace('\\', '/')
                if correct != name:
                    total += 1
                    return m.group(1) + '"' + correct + '"'
                return m.group(0)

            t = INCLUDE_RE.sub(repl, t)
            if t != orig:
                open(p, 'w', encoding='utf-8').write(t)
                files += 1
    print('исправлено регистров: %d (файлов: %d)' % (total, files))


if __name__ == '__main__':
    main()
