# src/xrGame/CMakeLists.txt
# Игровая логика X-Ray Monolith

# ai/ вложен на 3 уровня (ai/monsters/<mutant>/...), ik/ содержит .cxx
file(GLOB XRGAME_SOURCES CONFIGURE_DEPENDS "*.cpp"
    "ai/*.cpp"
    "ai/*/*.cpp"
    "ai/*/*/*.cpp"
    "ai/*/*/*/*.cpp"
    "ui/*.cpp"
    "ik/*.cpp"
    "ik/*.cxx"
)
file(GLOB XRGAME_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp"
    "ai/*.h*" "ai/*/*.h*" "ai/*/*/*.h*" "ai/*/*/*/*.h*"
    "ui/*.h*"
    "ik/*.h"
)

if (ANDROID)
    list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

# XR_MONOLITH_PORT: в исходниках монолита нет класса CCharacterPhysicsSupport
# (только предварительное объявление), поэтому фича «сканирование» там же не
# дописана и никогда не компилировалась. Исключаем её из сборки.
list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*scanning_ability.*")

add_library(xrGame_obj OBJECT ${XRGAME_SOURCES} ${XRGAME_HEADERS})

target_include_directories(xrGame_obj PUBLIC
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

target_link_libraries(xrGame_obj PUBLIC
    xrCore
    xrEngine_obj
    xrAPI
    xrCDB_obj
    xrPhysics_obj
    xrParticles_obj
    xrSound_obj
    xrNetServer_obj
    xrServerEntities_obj
    xrXMLParser_obj
    xrImGui
    xrOPCODE
    xrODE
    xrLuaJIT
    xrLuabind
)

target_compile_definitions(xrGame_obj PUBLIC
    XRGAME_EXPORTS
)

# XR_MONOLITH_PORT: OBJECT-библиотека — PREFIX/OUTPUT_NAME неприменимы,
# промежуточные .o собирает общая библиотека xrEngine.

