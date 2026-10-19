# src/xrPhysics/CMakeLists.txt
# Физика X-Ray Monolith

file(GLOB XRPHYSICS_SOURCES "*.cpp")
file(GLOB XRPHYSICS_HEADERS "*.h" "*.hpp")

if (ANDROID)
    list(FILTER XRPHYSICS_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRPHYSICS_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

add_library(xrPhysics SHARED ${XRPHYSICS_SOURCES} ${XRPHYSICS_HEADERS})

target_include_directories(xrPhysics PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrPhysics PUBLIC
    xrCore
    xrODE
    xrCDB
)

set_target_properties(xrPhysics PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrPhysics"
)
