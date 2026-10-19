# src/Layers/xrRender/CMakeLists.txt
# Общий рендер (DS-graph, сектора, менеджеры шейдеров)

file(GLOB XRRENDER_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRRENDER_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

# XR_MONOLITH_PORT: на Android в эту же библиотеку добавляются исходники
# xrAPI — см. Layers/CMakeLists.txt. Модули ссылаются друг на друга
# (Render <-> RenderFactoryImpl), и на ELF с --no-undefined такая циклическая
# ссылка не линкуется.
if (ANDROID)
    file(GLOB XRAPI_SOURCES CONFIGURE_DEPENDS "../xrAPI/*.cpp")
    list(APPEND XRRENDER_SOURCES ${XRAPI_SOURCES})
endif()

if (ANDROID)
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
    # D3D-специфика не нужна под GLES
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*D3D.*\\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*DX10.*\\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*dx11.*\\.cpp$")
endif()

add_library(xrRender SHARED ${XRRENDER_SOURCES} ${XRRENDER_HEADERS})

target_include_directories(xrRender PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../..
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Include/xrAPI
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Common
    ${CMAKE_CURRENT_SOURCE_DIR}/../xrAPI
)

target_link_libraries(xrRender PUBLIC
    xrCore
    xrCDB
    xrImGui
)

if (NOT ANDROID)
    target_link_libraries(xrRender PUBLIC xrAPI)
endif()

target_compile_definitions(xrRender PRIVATE
    XRRENDER_EXPORTS
)

set_target_properties(xrRender PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrRender"
)
