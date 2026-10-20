"""Автоматическая доставка include по сообщениям компилятора.

Берёт лог сборки, для каждой ошибки вида
    «use of undeclared identifier 'X'»
    «member access into incomplete type 'X'»
    «unknown type name 'X'»
находит заголовок, где X определён, и добавляет его include в файл, где
ошибка возникла.

Запуск:  python3 tools/add_missing_includes_auto.py [лог_сборки]
"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

LOG = sys.argv[1] if len(sys.argv) > 1 else '/tmp/opencode/last_build.log'
if not os.path.exists(LOG):
    LOG = '/tmp/opencode/b6.log'

ERR = re.compile(
    r"^(?P<file>/[^\s:]+\.(?:cpp|h|hpp|inl)):(?P<line>\d+):(?P<col>\d+): "
    r"error: (?P<msg>(?:use of undeclared identifier|member access into incomplete type|"
    r"unknown type name) '(?P<sym>[^']+)')", re.M)

# каталоги, где ищем определение символа
SEARCH = [
    'src/xrCore', 'src/xrCDB', 'src/xrEngine', 'src/xrGame', 'src/xrGame/ai',
    'src/xrGame/ai/monsters', 'src/xrGame/ai/monsters/basemonster',
    'src/xrGame/ai/monsters/rats', 'src/xrGame/ai/monsters/animals',
    'src/xrGame/ai/agents', 'src/xrGame/ai/behavior', 'src/xrGame/ui',
    'src/xrServerEntities', 'src/xrPhysics', 'src/xrParticles', 'src/xrSound',
    'src/Include', 'src/Include/xrRender', 'src/Include/xrAPI',
    'src/Layers/xrRender', 'src/Layers/xrRender_R2', 'src/Common',
]

DEF_RE = re.compile(
    r'^\s*(?:class|struct|enum(?:\s+class)?|union)\s+(?:\w+\s+)*?%s\b'
    r'|^\s*typedef\s+.*\b%s\s*;' % ('', ''))


def find_defining_header(symbol):
    """Ищет заголовок, где объявлен symbol."""
    pat = re.compile(
        r'\b(?:class|struct|union)\s+(?:\w+_API\s+|\w+\s+)*' + re.escape(symbol) + r'\b')
    pat2 = re.compile(r'typedef\s+[^;]*\b' + re.escape(symbol) + r'\s*;')
    best = None
    for d in SEARCH:
        dd = os.path.join(d, '')
        if not os.path.isdir(dd):
            continue
        for f in sorted(os.listdir(dd)):
            if not f.endswith(('.h', '.hpp')):
                continue
            p = os.path.join(dd, f)
            try:
                t = open(p, encoding='utf-8', errors='ignore').read()
            except OSError:
                continue
            if pat.search(t) or pat2.search(t):
                # предпочитаем заголовок с тем же именем
                if f == symbol + '.h':
                    return p
                if best is None:
                    best = p
    return best


def add_include(path, header):
    rel = os.path.relpath(header, os.path.dirname(path)).replace('\\', '/')
    if not rel.startswith('.'):
        rel = './' + rel
    s = open(path, encoding='utf-8', errors='ignore').read()
    if '#include "%s"' % rel in s:
        return False
    base = os.path.basename(header)
    if re.search(r'#include\s*"[^"]*%s"' % re.escape(base), s):
        return False
    lines = s.split('\n')
    idx = None
    for i, l in enumerate(lines[:40]):
        if l.startswith('#include'):
            idx = i
            break
    if idx is None:
        for i, l in enumerate(lines[:40]):
            if l.startswith('#pragma once'):
                idx = i
                break
    if idx is None:
        return False
    lines.insert(idx + 1, '#include "%s"' % rel)
    open(path, 'w', encoding='utf-8').write('\n'.join(lines))
    return True


def main():
    if not os.path.exists(LOG):
        print('лог не найден:', LOG)
        return
    text = open(LOG, encoding='utf-8', errors='ignore').read()
    pairs = []
    for m in ERR.finditer(text):
        pairs.append((m.group('file'), m.group('sym')))
    # уникальные (файл, символ)
    seen = set()
    uniq = []
    for f, s in pairs:
        if (f, s) in seen:
            continue
        seen.add((f, s))
        uniq.append((f, s))
    print('ошибок с неизвестным типом: %d (уникальных пар: %d)' % (len(pairs), len(uniq)))

    cache = {}
    added = 0
    for f, sym in uniq:
        if sym not in cache:
            cache[sym] = find_defining_header(sym)
        hdr = cache[sym]
        if not hdr:
            continue
        if not os.path.isfile(f):
            continue
        if add_include(f, hdr):
            added += 1
    print('добавлено include: %d' % added)


if __name__ == '__main__':
    main()
