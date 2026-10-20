"""Снимает затенение имён шаблонных параметров в a_star.h / dijkstra.h.

Структура параметров класса (на примере dijkstra.h):

    template <
        ...
        template <typename _T> class _vertex,                        // ВНЕШНИЙ
        template<typename T1, typename T2> class _builder_allocator_constructor = ...,
        template <typename _1, typename _2, typename _3, template<...> class _4>
        class _manager_builder_allocator_constructor = ...,
        template <
            typename _algorithm, ...
            template <typename _T> class _vertex,                    // ВНУТРЕННИЙ
            template<typename T1, typename T2> class _builder_allocator_constructor = ...,
            ...
        >
        class _data_storage_constructor = CDataStorageConstructor,
        ...
    >
    class CDijkstra { ... };

Внутренние имена перекрывают внешние ([temp.local]/6 — MSVC прощал, clang
нет). Тело класса использует ВНЕШНИЕ имена (внутренние там не в области
видимости), поэтому переименовываем:

  * внешние  -> _tpl-суффикс;
  * внутренние -> _in-суффикс;
  * параметры-заглушки _1/_2/_3 -> T1/T2/T3 (везде).

Запуск:  python3 tools/fix_a_star_shadowing.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

OUTER = {
    '_vertex': '_vertex_tpl',
    '_builder_allocator_constructor': '_builder_allocator_constructor_tpl',
    '_manager_builder_allocator_constructor': '_manager_builder_allocator_constructor_tpl',
}
INNER = {
    '_vertex': '_vertex_in',
    '_builder_allocator_constructor': '_builder_allocator_constructor_in',
    '_manager_builder_allocator_constructor': '_manager_builder_allocator_constructor_in',
}


def match_list(text, start):
    """Ищет конец списка '<' ... '>' начиная с позиции '<'."""
    depth = 0
    i = start
    while i < len(text):
        if text[i] == '<':
            depth += 1
        elif text[i] == '>':
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return -1


def rename_outside_nested(text, mapping):
    """Переименовывает идентификаторы, не находящиеся внутри вложенных '<'..'>'."""
    out = []
    depth = 0
    buf = ''
    for ch in text:
        if ch == '<':
            if depth == 0:
                out.append(ren(buf, mapping))
                buf = ''
            depth += 1
            out.append(ch)
            continue
        if ch == '>':
            depth -= 1
            if depth <= 0:
                out.append(ren(buf, mapping))
                buf = ''
                depth = 0
            out.append(ch)
            continue
        if depth == 0:
            buf += ch
        else:
            out.append(ch)
    out.append(ren(buf, mapping))
    return ''.join(out)


def rename_placeholders(text):
    """Переименовывает параметры-заглушки _1/_2/_3 так, чтобы имя было
    уникально на каждом уровне вложенности (иначе они перекрывают друг
    друга)."""
    out = []
    depth = 0
    buf = ''
    for ch in text:
        if ch == '<':
            if depth == 0:
                out.append(flush_ph(buf, depth))
                buf = ''
            depth += 1
            out.append(ch)
            continue
        if ch == '>':
            depth -= 1
            if depth <= 0:
                out.append(flush_ph(buf, depth))
                buf = ''
                depth = 0
            out.append(ch)
            continue
        if depth == 0:
            buf += ch
        else:
            out.append(ch)
    out.append(flush_ph(buf, depth))
    return ''.join(out)


def flush_ph(buf, depth):
    return re.sub(r'\b_(\d+)\b', lambda mm: 'T' + mm.group(1) + '_l%d' % depth, buf)


def ren(text, mapping):
    for old, new in mapping.items():
        text = re.sub(r'\b%s\b' % re.escape(old), new, text)
    return text


def process(path, class_name):
    s = open(path, encoding='utf-8').read()

    # 1) внешний список параметров класса
    m = re.search(r'\nclass %s\b' % class_name, s)
    if not m:
        return False
    j = s.rfind('>', 0, m.start())
    i = j
    depth = 0
    while i >= 0:
        if s[i] == '>':
            depth += 1
        elif s[i] == '<':
            depth -= 1
            if depth == 0:
                break
        i -= 1
    k = s.rfind('template', 0, i)
    outer = s[k:j+1]

    # 2) внутри внешнего списка — вложенный список «typename _algorithm»
    a = outer.find('typename _algorithm')
    if a < 0:
        return False
    b = outer.rfind('template <', 0, a)
    e = match_list(outer, outer.index('<', b))
    inner = outer[b:e]
    new_inner = ren(inner, INNER)
    # заглушки _1/_2/_3 -> T1/T2/T3 во всех уровнях
    new_inner = rename_placeholders(new_inner)
    new_outer = outer[:b] + new_inner + outer[e:]
    # внешние имена и заглушки на верхнем уровне
    new_outer = rename_outside_nested(new_outer, OUTER)
    new_outer = rename_placeholders(new_outer)
    s = s[:k] + new_outer + s[j+1:]

    # 3) тело класса использует внешние имена
    m = re.search(r'\nclass %s\b' % class_name, s)
    body = s[m.start():]
    body = ren(body, OUTER)
    body = rename_placeholders(body)
    s = s[:m.start()] + body

    open(path, 'w', encoding='utf-8').write(s)
    return True


def process_inline(path, macro_name):
    """Тот же список параметров продублирован в макросе."""
    s = open(path, encoding='utf-8').read()
    i = s.find('#define TEMPLATE_SPECIALIZATION')
    if i < 0:
        return False
    j = s.find('\n\n', i)
    block = s[i:j]
    nb = block
    # внутренние имена — те, что после «typename _algorithm»
    a = nb.find('typename _algorithm')
    if a >= 0:
        b = nb.rfind('template <', 0, a)
        e = match_list(nb, nb.index('<', b))
        nb = nb[:b] + ren(nb[b:e], INNER) + nb[e:]
    nb = rename_outside_nested(nb, OUTER)
    nb = rename_placeholders(nb)
    s = s[:i] + nb + s[j:]

    # макрос, передающий параметры (CSDijkstra / CSAStar)
    i = s.find('#define %s ' % macro_name)
    if i >= 0:
        j = s.find('\n\n', i)
        block = s[i:j]
        nb = ren(block, OUTER)
        nb = rename_placeholders(nb)
        s = s[:i] + nb + s[j:]
    open(path, 'w', encoding='utf-8').write(s)
    return True


print('dijkstra.h:', process('src/xrGame/dijkstra.h', 'CDijkstra'))
print('dijkstra_inline.h:', process_inline('src/xrGame/dijkstra_inline.h', 'CSDijkstra'))
print('a_star.h:', process('src/xrGame/a_star.h', 'CAStar'))
print('a_star_inline.h:', process_inline('src/xrGame/a_star_inline.h', 'CSAStar'))
