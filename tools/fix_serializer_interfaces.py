"""Сериализация: проверка ISerializable -> IPureSerializeObject.

В монолите нет класса ISerializable в том виде, как он есть в openxray:
сохраняемые классы наследуют IPureSerializeObject<IReader, IWriter>
(SGameTaskKey, CPatrolPoint и др.). Из-за этого шаблоны object_saver /
object_loader выбирали ветку «сохранять как сырые данные» и упирались в
static_assert «Cannot save polymorphic classes as binary data».

Запуск:  python3 tools/fix_serializer_interfaces.py
"""
import re

for p in ('src/Common/object_saver.h', 'src/Common/object_loader.h'):
    s = open(p, encoding='utf-8').read()
    if 'is_base_and_derived<ISerializable, T>' not in s:
        continue
    s = s.replace('is_base_and_derived<ISerializable, T>',
                  'is_base_and_derived<IPureSerializeObject<IReader, IWriter>, T>')
    open(p, 'w', encoding='utf-8').write(s)
    print('%s: ISerializable -> IPureSerializeObject<IReader, IWriter>' % p)

# ISerializable в object_interfaces.h больше не нужен — но оставим его
# (на него ссылаются object_cloner/comparer/destroyer).
