"""Пакет правок D: шаблоны графа, окружение, скриптовый слой.

Запуск:  python3 tools/fix_batch_d.py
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


# --- 1) CEdge: имя из зависимого базового класса -----------------------------
# Члены зависимого базового класса не видны при разборе шаблона — нужен
# явный using. MSVC искал их и при определении, clang — нет.
sub_once('src/xrGame/graph_edge.h',
         '''private:
	typedef CEdgeBase<_edge_weight_type, _vertex_type> inherited;

private:
	_edge_data_type m_data;''',
         '''private:
	typedef CEdgeBase<_edge_weight_type, _vertex_type> inherited;

	// XR_MONOLITH_PORT: имя из зависимого базового класса при разборе шаблона
	// не ищется (clang), поэтому вводим его явно.
	using _vertex_id_type = inherited::_vertex_id_type;

private:
	_edge_data_type m_data;''',
         'graph_edge.h: using _vertex_id_type в CEdge')

# --- 2) CGraphAbstract: убрать typedef, перекрывающий параметр шаблона ------
sub_once('src/xrGame/graph_abstract.h',
         '\ttypedef _vertex_id_type _vertex_id_type;\n',
         '\t// XR_MONOLITH_PORT: typedef _vertex_id_type _vertex_id_type; удалён —\n'
         '\t// он перекрывал имя параметра шаблона.\n',
         'graph_abstract.h: убран затеняющий typedef')

# --- 3) graph_vertex_inline.h: зависимое имя EDGES::const_iterator ----------
sub_once('src/xrGame/graph_vertex_inline.h',
         'EDGES::const_iterator I = std::find(edges().begin(), edges().end(), vertex_id);',
         'typename EDGES::const_iterator I = std::find(edges().begin(), edges().end(), vertex_id);',
         'graph_vertex_inline.h: typename для EDGES::const_iterator')

# --- 4) PhraseScript.h: вернуть член m_ScriptActions -------------------------
p = 'src/xrGame/PhraseScript.h'
s = read(p)
if 'ACTION_NAME_VECTOR m_ScriptActions;' not in s:
    s = s.replace('\tDEFINE_VECTOR(shared_str, ACTION_NAME_VECTOR, ACTION_NAME_VECTOR_IT);\n',
                  '\tDEFINE_VECTOR(shared_str, ACTION_NAME_VECTOR, ACTION_NAME_VECTOR_IT);\n'
                  '\tACTION_NAME_VECTOR m_ScriptActions;\n', 1)
    write(p, s)
    log.append('PhraseScript.h: возвращён член m_ScriptActions')

# --- 5) script_sound_type.h: нужны перечислители ESoundTypes ----------------
add_include('src/xrServerEntities/script_sound_type.h', 'ai_sounds.h',
            'script_sound_type.h: +ai_sounds.h (перечислители ESoundTypes)')

# --- 6) xml_str_id_loader.h: delete_data не подходит для указателя ----------
sub_once('src/xrServerEntities/xml_str_id_loader.h',
         '\t\tif (0 == items_num)\n\t\t\tdelete_data(uiXml);',
         '\t\tif (0 == items_num)\n'
         '\t\t\t// XR_MONOLITH_PORT: delete_data рассчитан на объекты-значения,\n'
         '\t\t\t// здесь указатель — удаляем напрямую.\n'
         '\t\t\txr_delete(uiXml);',
         'xml_str_id_loader.h: xr_delete вместо delete_data')

# --- 7) Environment.h: IEnvDescriptorMixerRender нет в GL-слое -------------
# openxray-рендер смешивает дескрипторы окружения внутри себя
# (src/Layers/xrRender_R2/r2.h, CEnvDescriptorMixer), отдельного интерфейса
# IEnvDescriptorMixerRender в нём нет. Оставляем заглушку с теми же тремя
# вызовами, которые делал код Anomaly.
p = 'src/xrEngine/Environment.h'
s = read(p)
if 'IEnvDescriptorMixerRender' in s and 'class CEnvDescriptorMixerStub' not in s:
    stub = '''// XR_MONOLITH_PORT: интерфейса IEnvDescriptorMixerRender в GL-слое нет —
// openxray смешивает дескрипторы окружения внутри CEnvDescriptorMixer
// (src/Layers/xrRender_R2/r2.h). Коду Anomaly нужны три вызова
// (Destroy/Clear/lerp), поэтому оставляем заглушку с той же семантикой:
// вызовы не приводят к падению, реальное смешивание делает GL-рендерер.
class CEnvDescriptorMixerStub
{
public:
	void Destroy() {}
	void Clear() {}
	void lerp(const IEnvDescriptorRender* A, const IEnvDescriptorRender* B) {}
	IEnvDescriptorRender* operator*() const { return nullptr; }
};

'''
    s = s.replace('class ENGINE_API CEnvDescriptorMixer\n', stub + 'class ENGINE_API CEnvDescriptorMixer\n', 1)
    s = s.replace('\tFactoryPtr<IEnvDescriptorMixerRender> m_pDescriptorMixer;',
                  '\t// XR_MONOLITH_PORT: см. CEnvDescriptorMixerStub выше.\n'
                  '\tCEnvDescriptorMixerStub m_pDescriptorMixer;', 1)
    write(p, s)
    log.append('Environment.h: заглушка CEnvDescriptorMixerStub')

# --- 8) object_comparer.h: два одинаковых compare ---------------------------
p = 'src/Common/object_comparer.h'
s = read(p)
m = re.search(r'template <typename P>\nIC bool compare\(LPCSTR p0, LPSTR p1, const P& p\)\n\{\n.*?\n\}\n\n',
               s, re.S)
if m:
    write(p, s[:m.start()] + s[m.end():])
    log.append('Common/object_comparer.h: удалён дубликат compare(LPCSTR,LPSTR)')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
