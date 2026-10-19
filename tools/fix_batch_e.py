"""Пакет правок E: дубли заголовков object_*, скриптовый слой, устройство.

Запуск:  python3 tools/fix_batch_e.py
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


def sub_once(path, old, new, note):
    if not os.path.exists(path):
        return
    s = read(path)
    if old not in s:
        return
    write(path, s.replace(old, new, 1))
    log.append(note)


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


# --- 1) src/xrServerEntities/object_*.h дублируют src/Common/object_*.h ----
# Обе копии попадали в один TU — «redefinition of 'CCloner'».
# Каноничной делаем версию из src/Common (в ней ISerializable и type_traits).
for f in ('object_cloner.h', 'object_comparer.h', 'object_destroyer.h',
          'object_loader.h', 'object_saver.h'):
    p = 'src/xrServerEntities/' + f
    if not os.path.exists(p):
        continue
    s = read(p)
    if '../Common/' + f in s:
        continue
    write(p, '#pragma once\n\n'
            '// XR_MONOLITH_PORT: в дереве монолита были две копии этого\n'
            '// заголовка — здесь и в src/Common. Обе попадали в один TU и давали\n'
            '// «redefinition of CCloner/compare». Каноничная версия — в\n'
            '// src/Common (в ней ISerializable и type_traits).\n'
            '#include "../Common/%s"\n' % f)
    log.append('xrServerEntities/%s -> Common/%s' % (f, f))

# --- 2) PhraseScript.h: два одинаковых DEFINE_VECTOR в одном классе ---------
p = 'src/xrGame/PhraseScript.h'
s = read(p)
for name in ('ACTION_NAME_VECTOR', 'PRECONDITION_VECTOR'):
    decl = 'DEFINE_VECTOR(shared_str, %s, %s_IT);' % (name, name)
    if s.count(decl) > 1:
        first = s.find(decl)
        second = s.find(decl, first + 1)
        # удаляем второе вхождение вместе с последующей пустой строкой
        end = s.find('\n', second + len(decl)) + 1
        s = (s[:second]
             + ('\t// XR_MONOLITH_PORT: повторное объявление %s удалено\n'
                '\t// (в исходном файле оно было в двух местах).\n' % name)
             + s[end:])
        write(p, s)
        log.append('PhraseScript.h: удалено повторное объявление %s' % name)

# --- 3) xml_str_id_loader.h: T_INDEX не существует в этом классе -----------
sub_once('src/xrServerEntities/xml_str_id_loader.h',
         'int default_index = T_INDEX(-1)',
         'int default_index = -1',
         'xml_str_id_loader.h: T_INDEX(-1) -> -1')

# --- 4) script_sound_type.h: предварительное объявление перечисления -------
p = 'src/xrServerEntities/script_sound_type.h'
s = read(p)
s = re.sub(r'// XR_MONOLITH_PORT: ISO C\+\+.*?\nenum ESoundTypes : int;\n',
           '', s, flags=re.S)
s = re.sub(r'enum ESoundTypes : int;\n', '', s)
write(p, s)
log.append('script_sound_type.h: убрано предварительное объявление enum')

# --- 5) Render.h: дублирующее объявление ExportParticles --------------------
p = 'src/xrEngine/Render.h'
s = read(p)
s2 = re.sub(r'\t// Particles\n\tvirtual void ExportParticles\(\)\n\t\{\n\t\}\n\n'
            r'\tvirtual void ImportParticles\(\)\n\t\{\n\t\}\n\n', '', s)
if s2 != s:
    write(p, s2)
    log.append('Render.h: удалены дубли ExportParticles/ImportParticles')

# --- 6) graph_vertex_inline.h / graph_edge_inline.h: зависимые имена -------
for path, olds in (
    ('src/xrGame/graph_vertex_inline.h', [
        'VERTICES::iterator I = std::find(m_vertices.begin(), m_vertices.end(), vertex);',
        'EDGES::const_iterator I = std::find(edges().begin(), edges().end(), vertex_id);',
    ]),
    ('src/xrGame/graph_edge_inline.h', [
        'const _vertex_id_type& vertex_id) const',
    ]),
):
    if not os.path.exists(path):
        continue
    s = read(path)
    orig = s
    for old in olds:
        if old == 'const _vertex_id_type& vertex_id) const':
            s = s.replace('IC bool CSGraphEdge::operator==(const _vertex_id_type& vertex_id) const',
                          'IC bool CSGraphEdge::operator==(const typename CSGraphEdge::_vertex_id_type& vertex_id) const')
        else:
            s = s.replace(old, 'typename ' + old)
    if s != orig:
        write(path, s)
        log.append('%s: typename для зависимых имён' % path)

# --- 7) скриптовый слой: недостающие заголовки ------------------------------
add_include('src/xrServerEntities/script_engine.cpp', '../xrEngine/stdafx.h',
            'script_engine.cpp: +xrEngine/stdafx.h (READ_IF_EXISTS)')
add_include('src/xrServerEntities/script_ini_file_script.cpp', '../xrEngine/stdafx.h',
            'script_ini_file_script.cpp: +xrEngine/stdafx.h (pSettings)')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
