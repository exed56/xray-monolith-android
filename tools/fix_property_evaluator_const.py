"""property_evaluator_const: тип из зависимого базового класса.

_value_type — typedef из CPropertyEvaluator (зависимый базовый класс),
поэтому его нужно уточнять: typename inherited::_value_type.

Запуск:  python3 tools/fix_property_evaluator_const.py
"""
p = 'src/xrGame/property_evaluator_const.h'
s = open(p, encoding='utf-8').read()

old = '''protected:
	typedef CPropertyEvaluator<_object_type> inherited;

protected:
	_value_type m_value;'''

new = '''protected:
	typedef CPropertyEvaluator<_object_type> inherited;
	// XR_MONOLITH_PORT: тип из зависимого базового класса — нужно уточнение.
	typedef typename inherited::_value_type _value_type;

protected:
	_value_type m_value;'''

if old in s:
    s = s.replace(old, new, 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('property_evaluator_const.h: уточнён _value_type')
else:
    print('шаблон не найден')
