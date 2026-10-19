# src/xrSound/CMakeLists.txt
# Звуковая система (OpenAL)

file(GLOB XRSOUND_SOURCES "*.cpp")
file(GLOB XRSOUND_HEADERS "*.h" "*.hpp")

if (ANDROID)
    list(FILTER XRSOUND_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRSOUND_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

add_library(xrSound SHARED ${XRSOUND_SOURCES} ${XRSOUND_HEADERS})

target_include_directories(xrSound PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrSound PUBLIC
    xrCore
    xrCDB
    OpenAL::OpenAL
)

set_target_properties(xrSound PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrSound"
)
