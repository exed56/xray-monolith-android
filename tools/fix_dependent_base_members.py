"""Добавляет this-> к обращениям к членам зависимого базового класса.

В шаблоне класса unqualified-имена не ищутся в зависимом базовом классе
([temp.dep.candidate]). MSVC искал, clang — нет.

Обрабатываются только члены базового класса CAbstractLocationSelector;
собственные члены производного класса (m_selection_type,
m_previous_vertex_id, m_location_manager) и параметры функций
(dest_vertex_id) не затрагиваются.

Запуск:  python3 tools/fix_dependent_base_members.py
"""
import re

MEMBERS = [
    'used', 'perform_search', 'before_search', 'after_search',
    'm_failed', 'm_graph', 'm_evaluator', 'm_selected_vertex_id',
    'm_last_query_time', 'm_query_interval', 'm_path', 'm_restricted_object',
    'set_dest_path', 'set_dest_vertex',
]

FILES = [
    'src/xrGame/game_location_selector_inline.h',
    'src/xrGame/level_location_selector_inline.h',
]

for path in FILES:
    try:
        s = open(path, encoding='utf-8').read()
    except OSError:
        print('нет файла:', path)
        continue
    orig = s
    for m in MEMBERS:
        # не после . -> :: и не уже this->
        s = re.sub(r'(?<![\w.:>])%s\b' % re.escape(m), 'this->%s' % m, s)
    if s != orig:
        open(path, 'w', encoding='utf-8').write(s)
        print('%s: добавлен this->' % path)
