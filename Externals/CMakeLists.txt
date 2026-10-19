if (XRAY_USE_LUAJIT)
    add_subdirectory(LuaJIT-proj)
else()
    find_package(Lua51 REQUIRED)
endif()

# XR_MONOLITH_PORT: luabind берём из src/3rd party/luabind (форк monolith),
# см. src/3rd party/luabind/CMakeLists.txt.
add_subdirectory(xrLuaFix)
# XR_MONOLITH_PORT: OPCODE не собираем — monolith вендорит его внутри src/xrCDB,
# и вторая копия даёт дубли символов и несовпадение имён заголовков.
add_subdirectory(ode)

# Silence all warnings for external libraries
add_compile_options(${XRAY_DISABLE_WARNINGS})

add_subdirectory(GameSpy)
add_subdirectory(imgui-proj)

if (NOT TARGET xrLuabind)
    message(FATAL_ERROR
        "You probably have downloaded OpenXRay sources as ZIP archive, you can't do that. Use git to clone the repository.\n"
        "Read the build instructions: https://github.com/OpenXRay/xray-16/wiki"
    )
endif()
