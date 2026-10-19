# src/xrGame/CMakeLists.txt
# Игровая логика X-Ray Monolith

# ai/ вложен на 3 уровня (ai/monsters/<mutant>/...), ik/ содержит .cxx
file(GLOB XRGAME_SOURCES CONFIGURE_DEPENDS
    "*.cpp"
    "ai/*.cpp"
    "ai/*/*.cpp"
    "ai/*/*/*.cpp"
    "ai/*/*/*/*.cpp"
    "ui/*.cpp"
    "ik/*.cpp"
    "ik/*.cxx"
)
file(GLOB XRGAME_HEADERS CONFIGURE_DEPENDS
    "*.h" "*.hpp"
    "ai/*.h*" "ai/*/*.h*" "ai/*/*/*.h*" "ai/*/*/*/*.h*"
    "ui/*.h*"
    "ik/*.h"
)

if (ANDROID)
    list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

add_library(xrGame SHARED ${XRGAME_SOURCES} ${XRGAME_HEADERS})

target_include_directories(xrGame PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
    ${CMAKE_CURRENT_SOURCE_DIR}/../Layers
    ${CMAKE_CURRENT_SOURCE_DIR}/../Layers/xrAPI
    ${CMAKE_CURRENT_SOURCE_DIR}/../xrCDB
    # Lua-стек апстрима (monolith держит luajit/luabind в "3rd party")
    "${CMAKE_CURRENT_SOURCE_DIR}/../3rd party/luajit-2/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/../3rd party/luabind"
    "${CMAKE_CURRENT_SOURCE_DIR}/../3rd party/lua-extensions"
    "${CMAKE_CURRENT_SOURCE_DIR}/../3rd party/serial"
    "${CMAKE_CURRENT_SOURCE_DIR}/../3rd party/fast_dynamic_cast"
)

target_link_libraries(xrGame PUBLIC
    xrCore
    xrEngine
    xrAPI
    xrCDB
    xrPhysics
    xrParticles
    xrSound
    xrNetServer
    xrServerEntities
    xrXMLParser
    xrImGui
    xrOPCODE
    xrODE
    xrLuaJIT
    xrLuabind
)

target_compile_definitions(xrGame PUBLIC
    XRGAME_EXPORTS
)

set_target_properties(xrGame PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrGame"
)
