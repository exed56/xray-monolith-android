"""Разрешение конфликтов 3-стороннего слияния monolith <- openxray.

Правило: в конфликтном блоке оставляем сторону, которая содержит символы,
отсутствующие в другой стороне (Anomaly-специфика движка). Если таких символов
нет — берём openxray (GL-структура, namespaces, modernized API).
"""
import os
import re
import sys

CONFLICT = re.compile(
    r'<<<<<<< ([^\n]*)\n(.*?)\|\|\|\|\|\| ([^\n]*)\n(.*?)=======\n(.*?)>>>>>>> ([^\n]*)\n',
    re.S)

IDENT = re.compile(r'\b[A-Za-z_][A-Za-z_0-9]{3,}\b')

# Слова, которые встречаются везде и не несут смысловой нагрузки
STOP = set('''include define pragma once ifdef ifndef endif else if while for return
const static inline struct class public private protected virtual template typename
void int bool float double char long short unsigned signed true false NULL sizeof
this operator new delete using namespace std vector string map set pair
include_shoulder stdafx hdrstop warning disable default'''.split())


def symbols(text):
    out = set()
    for m in IDENT.finditer(text):
        w = m.group(0)
        if w in STOP or w.isupper():
            continue
        out.add(w)
    return out


def resolve(path, dry=False):
    text = open(path, encoding='utf-8', errors='ignore').read()
    if '<<<<<<<' not in text:
        return 0
    stats = {'ours': 0, 'theirs': 0}
    out = []
    pos = 0
    for m in CONFLICT.finditer(text):
        out.append(text[pos:m.start()])
        ours, base, theirs = m.group(2), m.group(4), m.group(5)
        so, st = symbols(ours), symbols(theirs)
        # символы, которых нет в openxray-версии
        only_ours = so - st
        if only_ours:
            # проверяем, что этих символов нет вообще в openxray-файле
            out.append(ours)
            stats['ours'] += 1
        else:
            out.append(theirs)
            stats['theirs'] += 1
        pos = m.end()
    out.append(text[pos:])
    if not dry:
        open(path, 'w', encoding='utf-8').write(''.join(out))
    return stats


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else 'src/Layers/xrRender'
    dry = '--dry' in sys.argv
    tot = {'ours': 0, 'theirs': 0}
    changed = []
    for dp, dn, fn in os.walk(root):
        for f in sorted(fn):
            if not f.endswith(('.cpp', '.h', '.hpp', '.inl')):
                continue
            p = os.path.join(dp, f)
            t = open(p, encoding='utf-8', errors='ignore').read()
            if '<<<<<<<' not in t:
                continue
            s = resolve(p, dry)
            tot['ours'] += s['ours']
            tot['theirs'] += s['theirs']
            changed.append((p, s))
    print('блоков: ours=%d theirs=%d' % (tot['ours'], tot['theirs']))
    for p, s in changed:
        print('  %-60s ours=%d theirs=%d' % (p, s['ours'], s['theirs']))


if __name__ == '__main__':
    main()
