# src/xrParticles/CMakeLists.txt
# Система частиц

file(GLOB XRPARTICLES_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRPARTICLES_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

if (ANDROID)
    list(FILTER XRPARTICLES_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRPARTICLES_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

add_library(xrParticles SHARED ${XRPARTICLES_SOURCES} ${XRPARTICLES_HEADERS})

target_include_directories(xrParticles PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrParticles PUBLIC
    xrCore
)

set_target_properties(xrParticles PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrParticles"
)
