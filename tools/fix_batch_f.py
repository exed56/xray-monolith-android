"""Пакет правок F: object_*.h, svector, скриптовый слой, остатки.

Запуск:  python3 tools/fix_batch_f.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

log = []


def read(p):
    return open(p, encoding='utf-8', errors='ignore').read()


def write(p, s):
    open(p, 'w', encoding='utf-8').write(s)


def add_include(path, inc, note):
    if not os.path.exists(path):
        return
    s = read(path)
    if inc in s:
        return
    lines = s.split('\n')
    idx = None
    for i, l in enumerate(lines[:40]):
        if l.startswith('#include'):
            idx = i
    if idx is None:
        for i, l in enumerate(lines[:40]):
            if l.startswith('#pragma once'):
                idx = i
                break
    if idx is None:
        return
    lines.insert(idx + 1, '#include "%s"' % inc)
    write(path, '\n'.join(lines))
    log.append(note)


# --- 1) object_*.h: нужен object_type_traits --------------------------------
for f in ('object_cloner.h', 'object_comparer.h', 'object_destroyer.h',
          'object_loader.h', 'object_saver.h'):
    add_include('src/Common/' + f, 'object_type_traits.h',
                'Common/%s: +object_type_traits.h' % f)

# --- 2) svector в монолите не имеет cbegin/cend ----------------------------
p = 'src/Common/object_saver.h'
s = read(p)
if 'data.cbegin()' in s:
    s = s.replace('auto I = data.cbegin();', 'auto I = data.begin();')
    s = s.replace('auto E = data.cend();', 'auto E = data.end();')
    write(p, s)
    log.append('Common/object_saver.h: cbegin/cend -> begin/end (svector)')

# --- 3) двойной typename ---------------------------------------------------
p = 'src/xrGame/graph_vertex_inline.h'
s = read(p)
if 'typename typename' in s:
    write(p, s.replace('typename typename ', 'typename '))
    log.append('graph_vertex_inline.h: убран двойной typename')

# --- 4) Render.h: дубли ExportParticles/ImportParticles ---------------------
p = 'src/xrEngine/Render.h'
s = read(p)
s2 = re.sub(r'\n[ \t]*// Particles\n[ \t]*virtual void ExportParticles\(\)\n[ \t]*\{\n[ \t]*\}\n\n'
            r'[ \t]*virtual void ImportParticles\(\)\n[ \t]*\{\n[ \t]*\}\n', '\n', s)
if s2 != s:
    write(p, s2)
    log.append('Render.h: удалены дубли ExportParticles/ImportParticles')

# --- 5) restriction_space.h: фиксируем базовый тип перечисления -------------
import glob as _g
_rs = _g.glob('src/**/restriction_space.h', recursive=True)
p = _rs[0] if _rs else None
s = read(p) if p else ''
if p and re.search(r'enum ERestrictorTypes\s*\{', s):
    s = re.sub(r'enum ERestrictorTypes\s*\{', 'enum ERestrictorTypes : u8\n\t{', s, count=1)
    write(p, s)
    log.append('restriction_space.h: enum ERestrictorTypes : u8')

# --- 6) INVALID_HANDLE_VALUE / LoadLibrary — только для Windows -------------
p = 'src/xrCore/../Common/PlatformLinux.inl'
s = read(p)
if '#define INVALID_HANDLE_VALUE' not in s:
    s += '''
// XR_MONOLITH_PORT: значение «недействительный дескриптор». На Windows это
// (HANDLE)(LONG_PTR)-1, на других платформах — -1.
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE (-1)
#endif
'''
    write(p, s)
    log.append('PlatformLinux.inl: INVALID_HANDLE_VALUE')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
