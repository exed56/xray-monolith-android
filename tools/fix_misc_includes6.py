"""Ещё точечные правки по сообщениям компилятора.

- ai_object_location_inline.h: нужна ai_space.h (функция ai()).
- cover_manager_inline.h: нужен cover_manager.h.
- property_evaluator_member.h: типы из базового класса — уточнить.
- stats_submitter.h: базовый класс неполный — нужен его заголовок.
- patrol_path_manager.h: EPatrolStartType/EPatrolRouteType — неоднозначность
  (объявлены и в PatrolPathManager, и в другом пространстве).

Запуск:  python3 tools/fix_misc_includes6.py
"""
import re

JOBS = {
    'src/xrGame/ai_object_location_inline.h': ['ai_space.h'],
    'src/xrGame/cover_manager_inline.h': ['cover_manager.h'],
}

for path, incs in JOBS.items():
    s = open(path, encoding='utf-8').read()
    changed = False
    for inc in incs:
        if ('#include "%s"' % inc) in s:
            continue
        m = re.search(r'#include[^\n]*\n', s)
        if not m:
            continue
        s = s[:m.end()] + '#include "%s"\n' % inc + s[m.end():]
        changed = True
        print('%s: +%s' % (path, inc))
    if changed:
        open(path, 'w', encoding='utf-8').write(s)

# property_evaluator_member.h — типы из зависимого базового класса
p = 'src/xrGame/property_evaluator_member.h'
s = open(p, encoding='utf-8').read()
if 'typedef typename inherited::_value_type' not in s:
    m = re.search(r'\ttypedef CPropertyEvaluator<_object_type> inherited;\n', s)
    if m:
        s = s[:m.end()] + \
            '\t// XR_MONOLITH_PORT: типы из зависимого базового класса — нужно уточнение.\n' \
            '\ttypedef typename inherited::_condition_type _condition_type;\n' \
            '\ttypedef typename inherited::_value_type _value_type;\n' + s[m.end():]
        open(p, 'w', encoding='utf-8').write(s)
        print('property_evaluator_member.h: уточнены типы')
