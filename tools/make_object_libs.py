#!/usr/bin/env python3
"""XR_MONOLITH_PORT: модульные CMakeLists -> OBJECT-библиотеки.

Зачем. Модули движка X-Ray циклически зависят друг от друга
(xrEngine <-> xrGame, xrPhysics <-> xrServerEntities), поэтому на Windows это
решено импортами между DLL, а в ELF с -Wl,--no-undefined — невозможно:
всё сливается в одну shared-библиотеку.

Проблема сливания: у каждого модуля свой "stdafx.h" (precompiled header с
разным набором включений), а include-пути у общей библиотеки общие. Модуль
xrPhysics, например, получает "stdafx.h" от того каталога, который стоит
раньше в списке include-путей, — и получает не тот.

Решение: каждый модуль собирается как OBJECT-библиотека со своими
include-путями (свой каталог — первым) и своими define'ами, а потом все
объекты сшиваются в одну shared-библиотеку. Циклы между OBJECT-библиотеками
CMake допускает (как и между STATIC), в отличие от SHARED.

Скрипт идемпотентен.
"""
import os
import re
import sys

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src")

# Модули, которые становятся OBJECT-библиотеками.
# (каталог, имя цели, имя OBJECT-цели)
MODULES = [
    ("xrCDB", "xrCDB", "xrCDB_obj"),
    ("xrParticles", "xrParticles", "xrParticles_obj"),
    ("xrSound", "xrSound", "xrSound_obj"),
    ("xrPhysics", "xrPhysics", "xrPhysics_obj"),
    ("xrServerEntities", "xrServerEntities", "xrServerEntities_obj"),
    ("xrNetServer", "xrNetServer", "xrNetServer_obj"),
    ("xrXMLParser", "xrXMLParser", "xrXMLParser_obj"),
    ("xrEngine", "xrEngine", "xrEngine_obj"),
    ("xrGame", "xrGame", "xrGame_obj"),
]

# Внешние (не наши) таргеты — их имена не меняем.
EXTERNAL = {
    "xrCore", "xrODE", "xrOPCODE", "xrImGui", "xrLuaJIT", "xrLuabind",
    "xrMaterialSystem", "xrGameSpy", "xrUICore", "xrAICore", "xrScriptEngine",
    "xrMiscMath", "SDL2", "OpenAL::OpenAL", "Ogg::Ogg", "Vorbis::Vorbis",
    "Vorbis::VorbisFile", "Theora::Theora", "imgui-proj", "luabind",
    "LUABIND_API", "tracy", "GLESv3", "EGL",
}

ALIAS = {name: obj for _, name, obj in MODULES}


def patch(path, target, obj):
    s = open(path, encoding="utf-8").read()
    orig = s

    # 1) SHARED -> OBJECT
    s = s.replace("add_library(%s SHARED " % target,
                  "add_library(%s OBJECT " % obj)

    # 2) ссылки на target внутри его же CMakeLists
    s = re.sub(r"(target_link_libraries\(\s*)%s(\s)" % re.escape(target),
               r"\1%s\2" % obj, s)
    s = re.sub(r"(target_compile_definitions\(\s*)%s(\s)" % re.escape(target),
               r"\1%s\2" % obj, s)
    s = re.sub(r"(target_include_directories\(\s*)%s(\s)" % re.escape(target),
               r"\1%s\2" % obj, s)
    s = re.sub(r"(set_target_properties\(\s*)%s(\s)" % re.escape(target),
               r"\1%s\2" % obj, s)

    # 3) ссылки на другие наши модули -> их OBJECT-варианты
    def fix_links(m):
        body = m.group(2)
        for name, alias in ALIAS.items():
            if name == target:
                continue
            body = re.sub(r"(?<![:\w])%s(?![\w])" % re.escape(name), alias, body)
        return m.group(1) + body + m.group(3)

    s = re.sub(r"(target_link_libraries\(\s*\w+_obj\s+(?:PUBLIC|PRIVATE|INTERFACE)\s*)(.*?)(\))",
               fix_links, s, flags=re.S)

    # 4) PREFIX/OUTPUT_NAME у OBJECT неприменимы
    s = re.sub(
        r"set_target_properties\(%s PROPERTIES\s*\n\s*PREFIX \"[^\"]*\"\s*\n\s*OUTPUT_NAME \"[^\"]*\"\s*\n\)" % obj,
        "# XR_MONOLITH_PORT: OBJECT-библиотека — PREFIX/OUTPUT_NAME неприменимы,\n"
        "# промежуточные .o собирает общая библиотека xrEngine.\n",
        s)

    # 5) install() для OBJECT в этом виде не поддерживается
    s = re.sub(r"if \(BUILD_SHARED_LIBS\)\s*\n\s*install\(TARGETS %s[^\)]*\)\s*\n\s*endif\(\)\s*\n" % obj,
               "", s)

    if s != orig:
        open(path, "w", encoding="utf-8").write(s)
        return True
    return False


def main():
    for sub, target, obj in MODULES:
        p = os.path.join(SRC, sub, "CMakeLists.txt")
        if not os.path.isfile(p):
            print("нет", p)
            continue
        if patch(p, target, obj):
            print("обновлён", sub)


if __name__ == "__main__":
    main()
