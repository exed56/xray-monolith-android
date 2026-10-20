"""this-> в action_planner_action_inline.h.

CActionPlannerAction наследует CActionBase (зависимый базовый класс) —
обращения к его членам (effects(), update(), ...) без this-> не находятся.

Запуск:  python3 tools/fix_action_planner_action_this.py
"""
import re

MEMBERS = [
    'effects', 'update', 'set_target_state', 'target_state', 'current_state',
    'init', 'setup', 'initialize', 'execute', 'finalize', 'weight',
    'set_inertia_time', 'start_level_time', 'inertia_time', 'completed',
    'set_property', 'property', 'set_weight', 'first_time', 'debug_log',
    'show', 'save', 'load', 'm_object', 'm_storage', 'm_start_level_time',
    'm_start_game_time', 'm_inertia_time', 'm_weight', 'm_first_time',
    'm_conditions', 'm_effects', 'm_action_name', 'm_use_log', 'm_switched',
]

p = 'src/xrGame/action_planner_action_inline.h'
s = open(p, encoding='utf-8').read()
orig = s

lines = s.split('\n')
out = []
for l in lines:
    # не трогаем строки-сигнатуры и вызовы вида inherited_xxx::yyy()
    if re.search(r'\)\s*(const)?\s*$', l) and re.search(r'\b(IC|void|bool|u32|float)\b', l) \
            and '=' not in l and '::' not in l:
        out.append(l)
        continue
    for m in MEMBERS:
        l = re.sub(r'(?<![\w.:>])%s\b' % re.escape(m), 'this->%s' % m, l)
    out.append(l)
s = '\n'.join(out)

if s != orig:
    open(p, 'w', encoding='utf-8').write(s)
    print('action_planner_action_inline.h: this-> добавлен')
