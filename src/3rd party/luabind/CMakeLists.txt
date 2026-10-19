# src/3rd party/luabind/CMakeLists.txt
# Привязки Lua
#
# XR_MONOLITH_PORT: используется именно форк luabind из monolith
# (ForserX/luabind-latest, src/3rd party/luabind), а не openxray-версия из
# Externals/luabind. Разница принципиальна: форк monolith добавил
# luabind::functor и другое API, на котором написан весь скриптовый слой
# (xrServerEntities/script_engine_*.cpp, xrGame/script_*). С Externals-версией
# это не компилируется: «implicit instantiation of undefined template
# luabind::functor<void>».
#
# Сам LuaJIT берётся из Externals/LuaJIT (OpenXRay-форк, ветка v2.1) — в
# monolith vendored LuaJIT 2.0.4, у которого НЕТ бэкенда ARM64, а под
# Android он бы работал только интерпретатором. Форк 2.1 ARM64 умеет.

file(GLOB LUABIND_SOURCES "*.cpp")
file(GLOB LUABIND_HEADERS "*.h" "*.hpp")

add_library(xrLuabind SHARED ${LUABIND_SOURCES} ${LUABIND_HEADERS})

target_include_directories(xrLuabind PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    # XR_MONOLITH_PORT: исходники luabind включают свои заголовки как
    # <luabind/xxx.hpp>, а лежат они вплотную к .cpp — то есть include-каталогом
    # должен быть "src/3rd party", а не сам каталог luabind.
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Common
    ${CMAKE_SOURCE_DIR}/Externals/LuaJIT/src
)

target_link_libraries(xrLuabind PUBLIC
    xrLuaJIT
)

set_target_properties(xrLuabind PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrLuabind"
)