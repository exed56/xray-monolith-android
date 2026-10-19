# src/xrCDB/CMakeLists.txt
# Коллизии/пространственные запросы

file(GLOB XRCDB_SOURCES "*.cpp")
file(GLOB XRCDB_HEADERS "*.h" "*.hpp")

if (ANDROID)
    list(FILTER XRCDB_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRCDB_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

add_library(xrCDB SHARED ${XRCDB_SOURCES} ${XRCDB_HEADERS})

target_include_directories(xrCDB PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrCDB PUBLIC
    xrCore
    xrOPCODE
)

set_target_properties(xrCDB PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrCDB"
)
