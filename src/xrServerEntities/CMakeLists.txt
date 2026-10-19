# src/xrServerEntities/CMakeLists.txt
# Сетевые/ALife-сущности

file(GLOB XRSERVERENTITIES_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRSERVERENTITIES_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

if (ANDROID)
    list(FILTER XRSERVERENTITIES_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRSERVERENTITIES_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

add_library(xrServerEntities SHARED ${XRSERVERENTITIES_SOURCES} ${XRSERVERENTITIES_HEADERS})

target_include_directories(xrServerEntities PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrServerEntities PUBLIC
    xrCore
    xrNetServer
)

set_target_properties(xrServerEntities PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrServerEntities"
)
