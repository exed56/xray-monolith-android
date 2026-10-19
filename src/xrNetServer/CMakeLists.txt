# src/xrNetServer/CMakeLists.txt
# Сеть

file(GLOB XRNETSERVER_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRNETSERVER_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

if (ANDROID)
    list(FILTER XRNETSERVER_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRNETSERVER_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

add_library(xrNetServer SHARED ${XRNETSERVER_SOURCES} ${XRNETSERVER_HEADERS})

target_include_directories(xrNetServer PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrNetServer PUBLIC
    xrCore
)

set_target_properties(xrNetServer PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrNetServer"
)
