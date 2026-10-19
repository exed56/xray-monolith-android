# src/Layers/xrRenderGL/CMakeLists.txt
# OpenGL ES рендер для Android (перенесен из openxray-android)

# Получаем список всех .cpp файлов в директории
file(GLOB XRRENDERGL_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRRENDERGL_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

add_library(xrRender_GL SHARED ${XRRENDERGL_SOURCES} ${XRRENDERGL_HEADERS})

target_include_directories(xrRender_GL PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Common
    ${CMAKE_CURRENT_SOURCE_DIR}/../xrRender
)

target_link_libraries(xrRender_GL PUBLIC
    xrCore
    xrAPI
    xrRender
    GLESv3
    EGL
)

set_target_properties(xrRender_GL PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrRender_GL"
)
