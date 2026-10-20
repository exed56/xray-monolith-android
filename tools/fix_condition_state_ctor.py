"""Конструктор CConditionState из готового вектора условий.

COperatorAbstract принимает CConditionState, а код монолита (CActionBase)
передаёт xr_vector<COperatorCondition>. В openxray такой конструктор
отсутствует, поэтому добавляем его (вместе с пересчётом хеша).

Запуск:  python3 tools/fix_condition_state_ctor.py
"""
p = 'src/xrGame/condition_state.h'
s = open(p, encoding='utf-8').read()

DECL = ('    // XR_MONOLITH_PORT: построение состояния из готового вектора условий.\n'
        '    // Нужен потому, что COperatorAbstract принимает CConditionState,\n'
        '    // а CActionBase передаёт xr_vector<COperatorCondition>.\n'
        '    IC CConditionState(const xr_vector<_world_property>& conditions);\n')

if 'IC CConditionState(const xr_vector<_world_property>& conditions);' not in s:
    anchor = '    IC CConditionState();\n'
    if anchor in s:
        s = s.replace(anchor, anchor + DECL, 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('condition_state.h: объявлен конструктор')

p = 'src/xrGame/condition_state_inline.h'
s = open(p, encoding='utf-8').read()

IMPL = '''// XR_MONOLITH_PORT: построение состояния из готового вектора условий.
TEMPLATE_SPECIALIZATION
IC CConditionStateAbstract::CConditionState(const xr_vector<typename CConditionStateAbstract::COperatorCondition>& conditions)
{
    m_hash = 0;
    m_conditions.reserve(conditions.size());
    for (auto& c : conditions)
    {
        m_conditions.push_back(c);
        m_hash ^= c.hash_value();
    }
}

'''

if 'CConditionStateAbstract::CConditionState(const xr_vector' not in s:
    anchor = 'TEMPLATE_SPECIALIZATION\nIC CConditionStateAbstract::~CConditionState()'
    if anchor in s:
        s = s.replace(anchor, IMPL + anchor, 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('condition_state_inline.h: реализован конструктор')
    else:
        print('якорь в condition_state_inline.h не найден')
