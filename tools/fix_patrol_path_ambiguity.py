"""Убирает неоднозначность EPatrolStartType и добавляет include в stats_submitter.h.

EPatrolStartType/EPatrolRouteType объявлены и в namespace
PatrolPathManager (patrol_path_manager_space.h), и в глобальной области
(PatrolPath/patrol_path.h из openxray) — при совместном включении имя
неоднозначно.

Запуск:  python3 tools/fix_patrol_path_ambiguity.py
"""
import re

p = 'src/xrGame/patrol_path_manager.h'
s = open(p, encoding='utf-8').read()
orig = s
s = s.replace('\tEPatrolStartType m_start_type;', '\tPatrolPathManager::EPatrolStartType m_start_type;')
s = s.replace('\tEPatrolRouteType m_route_type;', '\tPatrolPathManager::EPatrolRouteType m_route_type;')
s = re.sub(r'(?<![\w:])EPatrolStartType\b(?!::)', 'PatrolPathManager::EPatrolStartType', s)
s = re.sub(r'(?<![\w:])EPatrolRouteType\b(?!::)', 'PatrolPathManager::EPatrolRouteType', s)
# не трогаем уже квалифицированные и объявления в namespace
s = s.replace('PatrolPathManager::PatrolPathManager::', 'PatrolPathManager::')
if s != orig:
    open(p, 'w', encoding='utf-8').write(s)
    print('patrol_path_manager.h: имена уточнены')

p = 'src/xrGame/stats_submitter.h'
s = open(p, encoding='utf-8').read()
changed = False
for inc in ('../xrEngine/ISheduled.h', '../Common/Noncopyable.hpp'):
    if ('#include "%s"' % inc) in s:
        continue
    m = re.search(r'#include[^\n]*\n', s)
    if not m:
        continue
    s = s[:m.end()] + '#include "%s"\n' % inc + s[m.end():]
    changed = True
    print('stats_submitter.h: +%s' % inc)
if changed:
    open(p, 'w', encoding='utf-8').write(s)
