# src/3rd party/luabind/CMakeLists.txt
# Привязки Lua

file(GLOB LUABIND_SOURCES "*.cpp")
file(GLOB LUABIND_HEADERS "*.h" "*.hpp")

add_library(luabind SHARED ${LUABIND_SOURCES} ${LUABIND_HEADERS})

target_include_directories(luabind PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Common
)

target_link_libraries(luabind PUBLIC
    luajit-2
)

set_target_properties(luabind PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "luabind"
)
