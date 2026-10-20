"""Переводит макросы type_max/type_min/... в шаблонные функции.

В монолите это макросы:

    #define type_max(T) (std::numeric_limits<T>::max())

В openxray (оттуда взят слой рендера и часть ИИ) — шаблонные функции:

    template <class T> constexpr T type_max() { return std::numeric_limits<T>::max(); }

Из-за макроса форма «type_max<u8>» (без скобок) не работает: макрос с
аргументом срабатывает только при вызове «type_max(...)».

Скрипт заменяет определения макросов на шаблоны и переписывает все
использования «type_max(X)» в «type_max<X>()».

Запуск:  python3 tools/fix_type_max_macro.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

NAMES = ['type_max', 'type_min', 'type_zero', 'type_epsilon']


def rewrite_calls(text):
    """type_max(X) -> type_max<X>() (с учётом вложенных скобок)."""
    out = []
    i = 0
    n = len(text)
    while i < n:
        m = re.match(r'\b(%s)\s*\(' % '|'.join(NAMES), text[i:])
        if not m:
            out.append(text[i])
            i += 1
            continue
        name = m.group(1)
        start = i + m.end()          # позиция после '('
        depth = 1
        j = start
        while j < n and depth:
            if text[j] == '(':
                depth += 1
            elif text[j] == ')':
                depth -= 1
            j += 1
        arg = text[start:j-1]
        out.append('%s<%s>()' % (name, arg))
        i = j
    return ''.join(out)


def main():
    # 1) определения в xrCore/_types.h
    p = 'src/xrCore/_types.h'
    s = open(p, encoding='utf-8').read()
    if '#define type_max(T)' in s:
        s = s.replace('''// Type limits
#define type_max(T) (std::numeric_limits<T>::max())
#define type_min(T) (-std::numeric_limits<T>::max())
#define type_zero(T) (std::numeric_limits<T>::min())
#define type_epsilon(T) (std::numeric_limits<T>::epsilon())''','''// Type limits
// XR_MONOLITH_PORT: макросы заменены шаблонными функциями. Форма
// «type_max<u8>» (как в openxray) макросом не поддерживается: макрос с
// аргументом срабатывает только при вызове «type_max(...)».
template <class T>
constexpr T type_max() { return std::numeric_limits<T>::max(); }
template <class T>
constexpr T type_min() { return -std::numeric_limits<T>::max(); }
template <class T>
constexpr T type_zero() { return std::numeric_limits<T>::min(); }
template <class T>
constexpr T type_epsilon() { return std::numeric_limits<T>::epsilon(); }''')
        open(p, 'w', encoding='utf-8').write(s)
        print('_types.h: макросы -> шаблонные функции')

    # 2) все использования
    n = 0
    for dp, dn, fn in os.walk('src'):
        for f in fn:
            if not f.endswith(('.h', '.hpp', '.cpp', '.inl')):
                continue
            p = os.path.join(dp, f)
            try:
                s = open(p, encoding='utf-8', errors='ignore').read()
            except OSError:
                continue
            s2 = rewrite_calls(s)
            if s2 != s:
                open(p, 'w', encoding='utf-8').write(s2)
                n += 1
    print('файлов с переписанными вызовами: %d' % n)


if __name__ == '__main__':
    main()
