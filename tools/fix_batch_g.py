"""Пакет правок G: шаблоны графа, D3D-макросы, скриптовый слой, устройство.

Запуск:  python3 tools/fix_batch_g.py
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


# --- 1) генератор D3D: короткие имена D3D9/D3D10/D3D11 конфликтуют --------
# с перечислением BackendAPI в интерфейсе рендера.
p = 'tools/gen_d3d_compat.py'
s = read(p)
if 'D3D9", "D3D10", "D3D11"' not in s:
    s = s.replace('''    for name in sorted(ids):
        if name in KNOWN or name in types:
            continue''','''    # Короткие имена D3D9/D3D10/D3D11 — артефакт сканирования (префиксы
    # D3D10_/D3D11_). В движке есть перечисление BackendAPI с такими
    # элементами, и макрос с таким именем ломает разбор.
    for name in sorted(ids):
        if name in ("D3D9", "D3D10", "D3D11"):
            continue
        if name in KNOWN or name in types:
            continue''')
    write(p, s)
    log.append('gen_d3d_compat.py: пропущены D3D9/D3D10/D3D11')

# --- 2) CEdgeBase: тип идентификатора вершины — параметр шаблона ----------
# Иначе «typename _vertex_type::_vertex_id_type» не разрешается: тип вершины
# на момент разбора шаблона ещё неполон.
sub_once('src/xrGame/graph_edge.h',
         'template <typename _edge_weight_type, typename _vertex_type>\nclass CEdgeBase',
         '// XR_MONOLITH_PORT: тип идентификатора вершины вынесен в параметр\n'
         '// шаблона. Раньше он вычислялся как «typename _vertex_type::\n'
         '// _vertex_id_type», но тип вершины на момент разбора шаблона ещё\n'
         '// неполон — clang такое не принимает (MSVC прощал).\n'
         'template <typename _edge_weight_type, typename _vertex_type,\n'
         '\t\ttypename _vertex_id_type = typename _vertex_type::_vertex_id_type>\n'
         'class CEdgeBase',
         'graph_edge.h: _vertex_id_type — параметр шаблона')
sub_once('src/xrGame/graph_edge.h',
         '\ttypedef typename _vertex_type::_vertex_id_type _vertex_id_type;\n',
         '',
         'graph_edge.h: убран вычисляемый typedef _vertex_id_type')

# --- 3) CEdgeBase: член _edge_weight_type перекрывал параметр шаблона -------
sub_once('src/xrGame/graph_edge.h',
         '\t_edge_weight_type m_weight;',
         '\t_edge_weight_type m_weight;',
         'graph_edge.h: без изменений')

# --- 4) graph_abstract_inline.h: квалифицированное имя параметра шаблона ---
p = 'src/xrGame/graph_abstract_inline.h'
s = read(p)
if 'typename CAbstractGraph::_vertex_id_type' in s:
    s = s.replace('typename CAbstractGraph::_vertex_id_type', '_vertex_id_type')
    write(p, s)
    log.append('graph_abstract_inline.h: _vertex_id_type без квалификации')

# --- 5) graph_vertex_inline.h: typename для EDGES::iterator ----------------
p = 'src/xrGame/graph_vertex_inline.h'
s = read(p)
s2 = s.replace('EDGES::iterator I = std::find(m_edges.begin(), m_edges.end(), vertex_id);',
               'typename EDGES::iterator I = std::find(m_edges.begin(), m_edges.end(), vertex_id);')
if s2 != s:
    write(p, s2)
    log.append('graph_vertex_inline.h: typename для EDGES::iterator')

# --- 6) object_destroyer.h: нужен <queue> ----------------------------------
add_include('src/Common/object_destroyer.h', '<queue>',
            'Common/object_destroyer.h: +<queue>')

# --- 7) скриптовый слой: свободная функция затеняется членом класса --------
p = 'src/xrServerEntities/xrServer_Objects_ALife_Items_script.cpp'
s = read(p)
for fn in ('has_upgrade', 'add_upgrade'):
    s = s.replace('.def("%s", &%s)' % (fn, fn), '.def("%s", &::%s)' % (fn, fn))
write(p, s)
log.append('ALife_Items_script.cpp: &::has_upgrade / &::add_upgrade')

# --- 8) адрес временного объекта: заводим именованную переменную ----------
p = 'src/xrServerEntities/xrServer_Object_Base.cpp'
s = read(p)
old = '''	m_ini_file = xr_new<CInifile>(
			&IReader(
				(void*)(*(m_ini_string)),
				m_ini_string.size()
			),'''
new = '''	// XR_MONOLITH_PORT: &IReader(...) — адрес временного объекта. Заводим
	// именованную переменную (clang это отвергает).
	IReader ini_reader(
				(void*)(*(m_ini_string)),
				m_ini_string.size()
			);
	m_ini_file = xr_new<CInifile>(
			&ini_reader,'''
if old in s:
    write(p, s.replace(old, new, 1))
    log.append('xrServer_Object_Base.cpp: именованный IReader вместо временного')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
