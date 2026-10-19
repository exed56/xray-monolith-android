"""Пакет правок B: конкретные ошибки компилятора, найденные при сборке.

Каждая правка помечена комментарием с сутью. Скрипт идемпотентен.

Запуск:  python3 tools/fix_batch_b.py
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


# --- 1) IGame_Level.h: устаревшие relcase_register/unregister ----------------
# CObjectList::relcase_register в Anomaly принимает (callback, int* ID), а эти
# свободные функции передают только callback и нигде не вызываются.
p = 'src/xrEngine/IGame_Level.h'
s = read(p)
old = '''
template <typename _class_type>
void relcase_register(_class_type* self, void (xr_stdcall _class_type::* function_to_bind)(CObject*))
{
	g_pGameLevel->Objects.relcase_register(
		CObjectList::RELCASE_CALLBACK(
			self,
			function_to_bind)
	);
}

template <typename _class_type>
void relcase_unregister(_class_type* self, void (xr_stdcall _class_type::* function_to_bind)(CObject*))
{
	g_pGameLevel->Objects.relcase_unregister(
		CObjectList::RELCASE_CALLBACK(
			self,
			function_to_bind)
	);
}
'''
new = '''
// XR_MONOLITH_PORT: relcase_register/relcase_unregister в свободном виде
// удалены. CObjectList::relcase_register в Anomaly принимает (callback, int* ID)
// — идентификатор нужен для корректного удаления записи из списка.
// Рабочий вариант — класс pure_relcase (src/xrEngine/pure_relcase.h), он
// хранит m_ID сам. Эти две функции нигде не вызывались.
'''
if old in s:
    write(p, s.replace(old, new, 1))
    log.append('IGame_Level.h: удалены устаревшие relcase_*')

# --- 2) graph_vertex.h / graph_edge.h: typedef, перекрывающий параметр шаблона
sub_once('src/xrGame/graph_vertex.h',
         '\ttypedef _vertex_id_type _vertex_id_type;\n',
         '\t// XR_MONOLITH_PORT: typedef _vertex_id_type _vertex_id_type; удалён —\n'
         '\t// он перекрывал имя параметра шаблона (MSVC прощал, clang нет).\n',
         'graph_vertex.h: убран typedef, перекрывающий параметр шаблона')
sub_once('src/xrGame/graph_edge.h',
         '\ttypedef _edge_weight_type _edge_weight_type;\n',
         '\t// XR_MONOLITH_PORT: typedef _edge_weight_type _edge_weight_type; удалён —\n'
         '\t// он перекрывал имя параметра шаблона.\n',
         'graph_edge.h: убран typedef, перекрывающий параметр шаблона')

# --- 3) PhraseScript.h: один и тот же typedef объявлен дважды ---------------
p = 'src/xrGame/PhraseScript.h'
s = read(p)
if s.count('DEFINE_VECTOR(shared_str, ACTION_NAME_VECTOR, ACTION_NAME_VECTOR_IT);') > 1:
    first = s.find('DEFINE_VECTOR(shared_str, ACTION_NAME_VECTOR, ACTION_NAME_VECTOR_IT);')
    second = s.find('DEFINE_VECTOR(shared_str, ACTION_NAME_VECTOR, ACTION_NAME_VECTOR_IT);', first + 1)
    # удаляем второе объявление вместе с последующей строкой-членом
    end = s.find('\n', s.find('\n', second) + 1)
    s = s[:second] + ('\t// XR_MONOLITH_PORT: повторное объявление ACTION_NAME_VECTOR\n'
                       '\t// удалено (было в двух местах файла).\n') + s[end:]
    write(p, s)
    log.append('PhraseScript.h: удалено повторное объявление ACTION_NAME_VECTOR')

# --- 4) Render.h: дублирующее объявление ExportParticles --------------------
p = 'src/xrEngine/Render.h'
s = read(p)
old = '''	// Particles
	virtual void ExportParticles()
	{
	}

	virtual void ImportParticles()
	{
	}

'''
if old in s:
    write(p, s.replace(old, '', 1))
    log.append('Render.h: удалены дублирующиеся ExportParticles/ImportParticles')

# --- 5) Include/xrRender: конфликт Fbox3/Fobb с xrCore --------------------
# openxray объявляет struct Fbox3/Fobb, в monolith это typedef'ы в
# src/xrCore/_fbox.h и src/xrCore/_obb.h.
for p in ('src/Include/xrRender/Kinematics.h', 'src/Include/xrRender/DrawUtils.h'):
    if not os.path.exists(p):
        continue
    s = read(p)
    orig = s
    s = s.replace('struct Fbox3;\nusing Fbox = Fbox3;\n',
                  '// XR_MONOLITH_PORT: Fbox3 и Fobb определены в xrCore\n'
                  '// (src/xrCore/_fbox.h, src/xrCore/_obb.h) — здесь объявлять\n'
                  '// заново нельзя, это конфликт типов.\n'
                  '#include "xrCore/_fbox.h"\n'
                  '#include "xrCore/_obb.h"\n')
    s = s.replace('struct Fobb;\n',
                  '// Fbox3/Fobb — см. xrCore/_fbox.h и xrCore/_obb.h выше.\n')
    if s != orig:
        write(p, s)
        log.append('%s: Fbox3/Fobb из xrCore' % p)

# --- 6) xml_str_id_loader.h: нужен свободный шаблон delete_data -------------
add_include('src/xrServerEntities/xml_str_id_loader.h', 'Common/object_destroyer.h',
            'xml_str_id_loader.h: +Common/object_destroyer.h (свободный delete_data)')

# --- 7) xrServer_Objects.h: дублирующиеся inherited1/inherited2 -------------
p = 'src/xrServerEntities/xrServer_Objects.h'
s = read(p)
old = '''	typedef CSE_Abstract inherited1;
	typedef CSE_Visual inherited2;
'''
if old in s:
    write(p, s.replace(old, '\t// XR_MONOLITH_PORT: inherited1/inherited2 уже объявлены\n'
                             '\t// макросом SERVER_ENTITY_DECLARE_BEGIN2.\n', 1))
    log.append('xrServer_Objects.h: убраны дубли inherited1/inherited2')

# --- 8) object_factory_register.cpp: заголовки xrGame лежат в ../xrGame -----
p = 'src/xrServerEntities/object_factory_register.cpp'
s = read(p)
for h in ('level.h', 'gamepersistent.h', 'hudmanager.h', 'actor.h'):
    s = s.replace('#\tinclude "%s"' % h, '#\tinclude "../xrGame/%s"' % h)
write(p, s)
log.append('object_factory_register.cpp: пути к заголовкам xrGame')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
