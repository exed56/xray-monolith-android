# src/xrGame/CMakeLists.txt
# Игровая логика X-Ray Monolith

# ai/ вложен на 3 уровня (ai/monsters/<mutant>/...), ik/ содержит .cxx
# XR_MONOLITH_PORT: atlas_stalkercoppc_v1.c — файл на C (определяет
# ATLAS_GET_STAT_NAME для GameSpy), GLOB только по *.cpp его пропускал.
file(GLOB XRGAME_SOURCES CONFIGURE_DEPENDS "*.cpp" "*.c"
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
    # XR_MONOLITH_PORT: configs_dumper (использует Windows API)
    list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*configs_dumper\\.cpp$")
    # XR_MONOLITH_PORT: RegistryFuncs.cpp — работа с реестром Windows (HKEY).
    # На Android реестра нет, файл не компилируется.
    list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*RegistryFuncs\\.cpp$")
    # XR_MONOLITH_PORT: DynamicHeightMap.cpp обращается к xrXRC::BBoxCollide,
    # которого нет ни в монолитном, ни в openxray API — код не компилируется.
    list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*DynamicHeightMap\\.cpp$")
    list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

# XR_MONOLITH_PORT: в исходниках монолита нет класса CCharacterPhysicsSupport
# (только предварительное объявление), поэтому фича «сканирование» там же не
# дописана и никогда не компилировалась. Исключаем её из сборки.
list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*scanning_ability.*")

# XR_MONOLITH_PORT: в монолите эти файлы исключены из сборки
# (ExcludedFromBuild в xrGame.vcxproj): код не дописан/не компилируется.
list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*ai_rat_fsm\\.cpp$")
# XR_MONOLITH_PORT: danger_object.cpp в монолите СОБИРАЕТСЯ (в vcxproj нет
# ExcludedFromBuild) — из-за его исключения danger_manager.cpp не мог найти
# CDangerObject при линковке.
# XR_MONOLITH_PORT: doors_manager.cpp и stalker_velocity_collection.cpp
# в монолите исключены, но на них ссылается игровой код — собираем их.

# XR_MONOLITH_PORT: static_cast_checked_test.cpp — тест реализации
# static_cast_checked; в нём намеренно есть строки, которые не компилируются
# («the next 2 lines won't compile»). В монолите файл исключён из сборки.
list(FILTER XRGAME_SOURCES EXCLUDE REGEX ".*static_cast_checked_test\\.cpp$")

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
    # XR_MONOLITH_PORT: xrOPCODE не собирается отдельной библиотекой —
    # монолит вендорит OPCODE внутрь xrCDB (см. Externals/CMakeLists.txt).
    xrODE
    xrLuaJIT
    xrLuabind
)

target_compile_definitions(xrGame_obj PUBLIC
    XRGAME_EXPORTS
)

# XR_MONOLITH_PORT: OBJECT-библиотека — PREFIX/OUTPUT_NAME неприменимы,
# промежуточные .o собирает общая библиотека xrEngine.

