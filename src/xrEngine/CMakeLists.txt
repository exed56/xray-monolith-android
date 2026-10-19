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

add_library(xrEngine_obj OBJECT ${XRENGINE_SOURCES} ${XRENGINE_HEADERS})

target_include_directories(xrEngine_obj PUBLIC
    ${CMAKE_SOURCE_DIR}/Externals/LuaJIT/src
    ${CMAKE_SOURCE_DIR}/src/3rd party
    ${CMAKE_SOURCE_DIR}/src/3rd party/luabind
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
    ${CMAKE_CURRENT_SOURCE_DIR}/../Layers
    ${CMAKE_CURRENT_SOURCE_DIR}/../Layers/xrAPI
)

target_link_libraries(xrEngine_obj PUBLIC
    xrCore
    xrAPI
    xrCDB_obj
    xrSound_obj
    xrNetServer_obj
    xrImGui
    OpenAL::OpenAL
    Ogg::Ogg
    Theora::Theora
    SDL2::SDL2
)

target_compile_definitions(xrEngine_obj PRIVATE
    ENGINE_BUILD
)

# XR_MONOLITH_PORT: OBJECT-библиотека — PREFIX/OUTPUT_NAME неприменимы,
# промежуточные .o собирает общая библиотека xrEngine.

