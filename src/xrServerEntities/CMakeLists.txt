# src/xrServerEntities/CMakeLists.txt
# Сетевые/ALife-сущности

file(GLOB XRSERVERENTITIES_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRSERVERENTITIES_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

if (ANDROID)
    list(FILTER XRSERVERENTITIES_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRSERVERENTITIES_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

add_library(xrServerEntities_obj OBJECT ${XRSERVERENTITIES_SOURCES} ${XRSERVERENTITIES_HEADERS})

target_include_directories(xrServerEntities_obj PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
    # XR_MONOLITH_PORT: скриптовый слой включает <lua.hpp> (LuaJIT) и
    # <luabind/...> (форк из src/3rd party).
    ${CMAKE_SOURCE_DIR}/Externals/LuaJIT/src
    ${CMAKE_SOURCE_DIR}/src/3rd party
    ${CMAKE_SOURCE_DIR}/src/3rd party/luabind
    # XR_MONOLITH_PORT: xrServerEntities на Windows собирался вместе с xrGame
    # и видел его каталог (alife_human_object_handler.h, level.h,
    # attachable_item.h, engineapi.h). При раздельной сборке путь надо задать
    # явно.
    ${CMAKE_SOURCE_DIR}/src/xrGame
    ${CMAKE_SOURCE_DIR}/src/xrEngine
)

target_link_libraries(xrServerEntities_obj PUBLIC
    xrCore
    xrNetServer_obj
)

# XR_MONOLITH_PORT: OBJECT-библиотека — PREFIX/OUTPUT_NAME неприменимы,
# промежуточные .o собирает общая библиотека xrEngine.


# XR_MONOLITH_PORT: XRGAME_EXPORTS определяет набор включений в
# script_engine_export.h. Без него подтягивается script_properties_list_helper.h,
# которого в дереве нет (в игровой сборке он не нужен).
target_compile_definitions(xrServerEntities_obj PUBLIC XRGAME_EXPORTS)
