"""Добавляет 'template <>' к определениям методов экспортёров скриптов.

В monolith экспортёры объявлены как
    typedef class_exporter<Fvector> CScriptFvector;
то есть CScriptFvector — это явная специализация шаблона. Определение её
метода вне класса в стандарте C++ требует 'template <>':

    template <>
    void CScriptFvector::script_register(lua_State* L) { ... }

MSVC это требование прощал, clang — нет («template specialization requires
'template<>'»).

Скрипт находит все такие typedef'ы и правит соответствующие определения.

Запуск:  python3 tools/fix_script_export_templates.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
os.chdir(ROOT)

TYPEDEF_RE = re.compile(
    r'typedef\s+(?:class_exporter|enum_exporter)\s*<[^>]*>\s*(CScript\w+)\s*;')
DEF_RE = re.compile(r'^(\s*)(void|bool|int|HRESULT)\s+(CScript\w+)::(\w+)\s*\(', re.M)

names = set()
for dp, dn, fn in os.walk('src'):
    dn[:] = [d for d in dn if d not in ('3rd party',)]
    for f in fn:
        if not f.endswith(('.h', '.hpp')):
            continue
        p = os.path.join(dp, f)
        t = open(p, encoding='utf-8', errors='ignore').read()
        for m in TYPEDEF_RE.finditer(t):
            names.add(m.group(1))

print('экспортёров-специализаций: %d' % len(names))

fixed_files = 0
fixed_defs = 0
for dp, dn, fn in os.walk('src'):
    dn[:] = [d for d in dn if d not in ('3rd party',)]
    for f in fn:
        if not f.endswith(('.cpp', '.inl')):
            continue
        p = os.path.join(dp, f)
        t = open(p, encoding='utf-8', errors='ignore').read()
        orig = t

        def repl(m):
            global fixed_defs
            if m.group(3) not in names:
                return m.group(0)
            fixed_defs += 1
            return '%stemplate <>\n%s%s %s::%s(' % (m.group(1), m.group(1),
                                                    m.group(2), m.group(3), m.group(4))

        t = DEF_RE.sub(repl, t)
        if t != orig:
            open(p, 'w', encoding='utf-8').write(t)
            fixed_files += 1

print('исправлено определений: %d (файлов: %d)' % (fixed_defs, fixed_files))
