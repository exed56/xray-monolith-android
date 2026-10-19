# src/Layers/xrRenderGL/CMakeLists.txt
# OpenGL ES бэкенд рендера для Android
#
# XR_MONOLITH_PORT: OBJECT-библиотека — объекты сшиваются в общую
# shared-библиотеку xrEngine (см. src/CMakeLists.txt). Отдельная .so на
# Android не нужна: GL-бэкенд обращается к внутренностям xrRender, а тот
# живёт в том же бинарнике.

file(GLOB XRRENDERGL_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRRENDERGL_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

add_library(xrRender_GL_obj OBJECT ${XRRENDERGL_SOURCES} ${XRRENDERGL_HEADERS})

target_include_directories(xrRender_GL_obj PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Common
    ${CMAKE_CURRENT_SOURCE_DIR}/../xrRender
)

target_link_libraries(xrRender_GL_obj PUBLIC
    xrCore
    xrRender_obj
    GLESv3
    EGL
)
