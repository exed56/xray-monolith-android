"""Пакет правок J: оставшиеся точечные ошибки.

Запуск:  python3 tools/fix_batch_j.py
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


def add_include(path, inc, note, after=None):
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


# --- 1) IGame_Level.h: нужен DLL_Pure (xrEngine/EngineAPI.h) ---------------
add_include('src/xrEngine/IGame_Level.h', 'EngineAPI.h',
            'IGame_Level.h: +EngineAPI.h (DLL_Pure)')

# --- 2) graph_edge_inline.h: у CEdgeBase теперь три параметра шаблона ------
sub_once('src/xrGame/graph_edge_inline.h',
         '''#define TEMPLATE_SPECIALIZATION template <\\
	typename _edge_weight_type,\\
	typename _vertex_type\\
>

#define CSGraphEdge CEdgeBase<_edge_weight_type,_vertex_type>''',
         '''// XR_MONOLITH_PORT: у CEdgeBase три параметра шаблона (тип идентификатора
// вершины вынесен в параметр), здесь должен быть полный список.
#define TEMPLATE_SPECIALIZATION template <\\
	typename _edge_weight_type,\\
	typename _vertex_type,\\
	typename _vertex_id_type\\
>

#define CSGraphEdge CEdgeBase<_edge_weight_type,_vertex_type,_vertex_id_type>''',
         'graph_edge_inline.h: TEMPLATE_SPECIALIZATION на 3 параметра')

# --- 3) ALife: свободная функция затеняется членом класса ------------------
sub_once('src/xrServerEntities/xrServer_Objects_ALife_Items_script.cpp',
         '.def("add_upgrade", &::add_upgrade)',
         '.def("add_upgrade", &CSE_ALifeInventoryItem::add_upgrade)',
         'ALife_Items_script.cpp: &CSE_ALifeInventoryItem::add_upgrade')

# --- 4) ALife: READ_IF_EXISTS / r_u32 --------------------------------------
add_include('src/xrServerEntities/xrServer_Objects_ALife_Items.cpp',
            '../xrEngine/stdafx.h',
            'ALife_Items.cpp: +xrEngine/stdafx.h (READ_IF_EXISTS)')

# --- 5) xrServer_Object_Base.cpp: IReader ----------------------------------
add_include('src/xrServerEntities/xrServer_Object_Base.cpp',
            '../xrCore/xrMemory.h',
            'xrServer_Object_Base.cpp: +xrCore/xrMemory.h (IReader)')

# --- 6) Environment.h: в заглушке нужен IEnvDescriptorRender ----------------
p = 'src/xrEngine/Environment.h'
s = read(p)
if 'class IEnvDescriptorRender' not in s:
    s = s.replace('''class CEnvDescriptorMixerStub
{''','''class IEnvDescriptorRender;

class CEnvDescriptorMixerStub
{''')
    write(p, s)
    log.append('Environment.h: предварительное объявление IEnvDescriptorRender')

# --- 7) script_storage.cpp: __try/__except (SEH MSVC) -----------------------
p = 'src/xrServerEntities/script_storage.cpp'
s = read(p)
if '__try' in s:
    # обрамляем блок #if defined(_MSC_VER) — на других платформах он не нужен
    s = re.sub(r'(\n[ \t]*)__try\n', r'\1#if defined(_MSC_VER)\1__try\n', s, count=1)
    write(p, s)
    log.append('script_storage.cpp: __try под #if defined(_MSC_VER)')

# --- 8) dSortTriPrimitive.h: GMLibrary -------------------------------------
add_include('src/xrPhysics/tri-colliderknoopc/dSortTriPrimitive.h',
            '../../xrEngine/GameMtlLib.h',
            'dSortTriPrimitive.h: +GameMtlLib.h (GMLibrary)')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
