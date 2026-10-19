"""Пакет правок C: конкретные ошибки компилятора, найденные при сборке.

Запуск:  python3 tools/fix_batch_c.py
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


# --- 1) ISerializable: в дереве монолита такого класса нет -----------------
p = 'src/Common/object_interfaces.h'
s = read(p)
if 'class ISerializable' not in s:
    s += '''
// XR_MONOLITH_PORT: в дереве монолита класса ISerializable нет (в openxray это
// базовый интерфейс с save/load, см. openxray-android/src/Common/
// object_interfaces.h). Шаблоны object_saver/object_loader проверяют
// is_base_and_derived<ISerializable, T> — объявляем пустой базовый класс,
// чтобы проверка всегда давала false и ветка сериализации не включалась.
class ISerializable
{
};
'''
    write(p, s)
    log.append('Common/object_interfaces.h: объявлен ISerializable')

# --- 2) object_comparer.h: два одинаковых compare(LPCSTR, LPSTR, P) ---------
p = 'src/Common/object_comparer.h'
s = read(p)
dup = '''template <typename P>
IC bool compare(LPCSTR p0, LPSTR p1, const P& p)
{
    return p(p0, p1);
}

'''
if dup in s:
    write(p, s.replace(dup, '', 1))
    log.append('Common/object_comparer.h: удалён дубликат compare(LPCSTR,LPSTR)')

# --- 3) PhraseScript.h: нужен макрос DEFINE_VECTOR --------------------------
add_include('src/xrGame/PhraseScript.h', '../xrCore/_stl_extensions.h',
            'PhraseScript.h: +_stl_extensions.h (DEFINE_VECTOR)')

# --- 4) graph_edge.h: typedef, перекрывающий параметр шаблона ---------------
sub_once('src/xrGame/graph_edge.h',
         '\ttypedef _vertex_type _vertex_type;\n',
         '\t// XR_MONOLITH_PORT: typedef _vertex_type _vertex_type; удалён —\n'
         '\t// он перекрывал имя параметра шаблона.\n',
         'graph_edge.h: убран typedef _vertex_type')

# --- 5) graph_edge_inline.h / graph_vertex_inline.h: зависимые имена ---------
sub_once('src/xrGame/graph_edge_inline.h',
         'IC bool CSGraphEdge::operator==(const _vertex_id_type& vertex_id) const',
         'IC bool CSGraphEdge::operator==(const typename CSGraphEdge::_vertex_id_type& vertex_id) const',
         'graph_edge_inline.h: typename для _vertex_id_type')
sub_once('src/xrGame/graph_vertex_inline.h',
         'VERTICES::iterator I = std::find(m_vertices.begin(), m_vertices.end(), vertex);',
         'typename VERTICES::iterator I = std::find(m_vertices.begin(), m_vertices.end(), vertex);',
         'graph_vertex_inline.h: typename для VERTICES::iterator')

# --- 6) restricted_object.h: перечисление с фиксированным базовым типом ----
sub_once('src/xrGame/restricted_object.h',
         '\tenum ERestrictorTypes;',
         '\t// XR_MONOLITH_PORT: фиксируем базовый тип — определение перечисления\n'
         '\t// в RestrictionSpace использует u8(0), и без этого clang считает,\n'
         '\t// что тип изменился.\n'
         '\tenum ERestrictorTypes : u8;',
         'restricted_object.h: enum ERestrictorTypes : u8')

# --- 7) script_sound_type.h: предварительное объявление enum ---------------
sub_once('src/xrServerEntities/script_sound_type.h',
         'enum ESoundTypes;',
         '// XR_MONOLITH_PORT: ISO C++ запрещает предварительное объявление\n'
         '// перечисления без базового типа («forward references to enum types»).\n'
         'enum ESoundTypes : int;',
         'script_sound_type.h: enum ESoundTypes : int')

# --- 8) _stdcall на не-Windows ----------------------------------------------
p = 'src/Common/PlatformLinux.inl'
s = read(p)
if '#define _stdcall' not in s:
    s = s.replace('// XR_MONOLITH_PORT', '''// XR_MONOLITH_PORT: соглашение о вызове. На Windows это __stdcall, на
// других платформах — пусто. Код движка печатает его в объявлениях методов
// (void _stdcall SendGameUpdateTo(IClient*)), и без определения clang
// не собирает.
#ifndef _stdcall
#define _stdcall
#endif

// XR_MONOLITH_PORT''', 1)
    write(p, s)
    log.append('PlatformLinux.inl: определён _stdcall')

# --- 9) object_interfaces.h в xrServerEntities: ISerializable нет, но нужны
#        IPureDestroyableObject — оставляем как есть.

# --- 10) xrXMLParser.cpp: DllMain только для Windows ------------------------
p = 'src/xrXMLParser/xrXMLParser.cpp'
s = read(p)
if 'DLL_PROCESS_ATTACH' in s and '#ifdef _WIN32' not in s.split('DLL_PROCESS_ATTACH')[0][-400:]:
    m = re.search(r'BOOL\s+WINAPI\s+DllMain', s)
    if m:
        start = s.rfind('\n', 0, m.start()) + 1
        i = s.index('{', m.start())
        depth = 0
        k = i
        while k < len(s):
            if s[k] == '{':
                depth += 1
            elif s[k] == '}':
                depth -= 1
                if depth == 0:
                    break
            k += 1
        end = k + 1
        body = s[start:end]
        s = (s[:start] + '#ifdef _WIN32\n'
             '// XR_MONOLITH_PORT: DllMain — только для Windows.\n'
             + body + '\n#endif\n' + s[end:])
        write(p, s)
        log.append('xrXMLParser.cpp: DllMain под #ifdef _WIN32')

print('применено правок: %d' % len(log))
for d in log:
    print('  ' + d)
