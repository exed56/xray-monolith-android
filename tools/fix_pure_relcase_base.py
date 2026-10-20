"""Открывает базовый класс pure_relcase (иначе не работает static_cast).

pure_relcase регистрирует обработчик отпускания кнопки. В openxray он
наследуется приватно:

    class Touch : private pure_relcase

а конструктор pure_relcase делает static_cast<class_type*>(this) — при
приватном базовом классе такой downcast запрещён (MSVC прощал, clang — нет).

Решение: сделать базовый класс публичным.

Запуск:  python3 tools/fix_pure_relcase_base.py
"""
import re

FILES = [
    'src/xrGame/game_sv_deathmatch.h',
    'src/xrEngine/Feel_Touch.h',
    'src/xrEngine/Feel_Vision.h',
]

for p in FILES:
    s = open(p, encoding='utf-8').read()
    s2 = s.replace('private pure_relcase', 'public pure_relcase')
    if s2 != s:
        open(p, 'w', encoding='utf-8').write(s2)
        print('%s: базовый класс pure_relcase стал публичным' % p)
