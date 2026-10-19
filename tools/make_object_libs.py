#!/usr/bin/env python3
"""XR_MONOLITH_PORT: перевод модулей движка в OBJECT-библиотеки на Android.

На Windows модули X-Ray образуют циклические зависимости (xrEngine <-> xrGame,
xrPhysics <-> xrServerEntities, xrSound -> xrEngine -> ...). Там это работает
за счёт механизма импортов между DLL: одна DLL может импортировать символ из
другой, которая её ещё не видела.

В ELF с -Wl,--no-undefined такой трюк невозможен: линкер требует, чтобы
каждый символ был определён, а цикл зависимостей CMake попросту
отказывается строить.

Решение на Android: все модули собираются как OBJECT-библиотеки, а затем
сшиваются в одну shared-библиотеку xrEngine. Внутренние ссылки при этом
не ограничены ничем, а наружу торчат только публичные API.

Скрипт идемпотентен: запускать можно многократно.
"""
import os
import re

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src")

# Модули, участвующие в циклах зависимостей.
OBJECT_MODULES = [
    "xrCDB", "xrParticles", "xrSound", "xrPhysics", "xrServerEntities",
    "xrNetServer", "xrXMLParser", "xrEngine", "xrGame",
]

# Имена, под которыми эти модули известны в target_link_libraries.
ALIASES = {m: m + "_obj" for m in OBJECT_MODULES}
ALIASES["xrEngine"] = "xrEngineObj"  # имя merged-библиотеки занято


def patch(path, module):
    s = open(path, encoding="utf-8").read()
    orig = s

    # 1) SHARED -> OBJECT
    s = s.replace("add_library(%s SHARED " % module,
                  "add_library(%s_obj OBJECT " % module)

    # 2) PREFIX/OUTPUT_NAME у OBJECT неприменимы
    s = re.sub(
        r"set_target_properties\(%s PROPERTIES\s*\n\s*PREFIX \"[^\"]*\"\s*\n\s*OUTPUT_NAME \"[^\"]*\"\s*\n\)" % module,
        "# XR_MONOLITH_PORT: OBJECT-библиотека — PREFIX/OUTPUT_NAME неприменимы,\n"
        "# промежуточные .o собирает общая библиотека xrEngine.\n",
        s)

    # 3) install() для OBJECT не поддерживается в этом виде
    s = re.sub(r"if \(BUILD_SHARED_LIBS\)\s*\n\s*install\(TARGETS %s[^\)]*\)\s*\n\s*endif\(\)\s*\n" % module,
               "", s)

    # 4) ссылки на другие модули перенаправляем на их OBJECT-варианты
    def fix_links(m):
        body = m.group(2)
        for mod, alias in ALIASES.items():
            if mod == module:
                continue
            body = re.sub(r"(?<![\w_])%s(?![\w_])" % mod, alias, body)
        # xrEngine_obj → xrEngineObj
        body = body.replace("xrEngine_obj", "xrEngineObj")
        return m.group(1) + body + m.group(3)

    s = re.sub(r"(target_link_libraries\(\s*%s\s+(?:PUBLIC|PRIVATE|INTERFACE)\s*)(.*?)(\))"
               % re.escape(module), fix_links, s, flags=re.S)

    # 5) имя самой библиотеки в её же CMakeLists
    s = s.replace("add_library(%s_obj OBJECT " % module,
                  "add_library(%s OBJECT " % ALIASES[module])
    s = re.sub(r"(target_link_libraries\(\s*)%s(\s+(?:PUBLIC|PRIVATE|INTERFACE))" % re.escape(module),
               r"\1%s\2" % ALIASES[module], s)
    s = re.sub(r"(target_compile_definitions\(\s*)%s(\s+(?:PUBLIC|PRIVATE|INTERFACE))" % re.escape(module),
               r"\1%s\2" % ALIASES[module], s)
    s = re.sub(r"(target_include_directories\(\s*)%s(\s+(?:PUBLIC|PRIVATE|INTERFACE))" % re.escape(module),
               r"\1%s\2" % ALIASES[module], s)
    s = re.sub(r"(set_target_properties\(\s*)%s(\s+PROPERTIES)" % re.escape(module),
               r"\1%s\2" % ALIASES[module], s)

    if s != orig:
        open(path, "w", encoding="utf-8").write(s)
        return True
    return False


def main():
    for mod in OBJECT_MODULES:
        p = os.path.join(SRC, mod, "CMakeLists.txt")
        if not os.path.isfile(p):
            print("нет", p)
            continue
        if patch(p, mod):
            print("обновлён", mod)


if __name__ == "__main__":
    main()
