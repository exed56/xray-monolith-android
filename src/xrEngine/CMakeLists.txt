# src/xrEngine/CMakeLists.txt
# Движок X-Ray Monolith

file(GLOB XRENGINE_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRENGINE_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

if (ANDROID)
    # Windows-only куски
    list(FILTER XRENGINE_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRENGINE_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
    list(FILTER XRENGINE_SOURCES EXCLUDE REGEX "Device_wndproc\\.cpp$")
    list(FILTER XRENGINE_SOURCES EXCLUDE REGEX "Text_Console\\.cpp$")
    list(FILTER XRENGINE_SOURCES EXCLUDE REGEX "mailSlot\\.cpp$")
    list(FILTER XRENGINE_SOURCES EXCLUDE REGEX "xr_input_xinput\\.cpp$")
    list(FILTER XRENGINE_SOURCES EXCLUDE REGEX "xrTheora_Surface_mmx\\.cpp$") # x86 MMX
endif()

add_library(xrEngine SHARED ${XRENGINE_SOURCES} ${XRENGINE_HEADERS})

target_include_directories(xrEngine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
    ${CMAKE_CURRENT_SOURCE_DIR}/../Layers
    ${CMAKE_CURRENT_SOURCE_DIR}/../Layers/xrAPI
)

target_link_libraries(xrEngine PUBLIC
    xrCore
    xrAPI
    xrCDB
    xrSound
    xrNetServer
    xrImGui
    OpenAL::OpenAL
    Ogg::Ogg
    Theora::Theora
    SDL2::SDL2
)

target_compile_definitions(xrEngine PRIVATE
    ENGINE_BUILD
)

set_target_properties(xrEngine PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrEngine"
)
