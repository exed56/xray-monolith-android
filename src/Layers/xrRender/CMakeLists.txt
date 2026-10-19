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

    # XR_MONOLITH_PORT: файлы, привязанные к D3D. На Android их заменяет
    # GLES-бэкенд (xrRenderGL/gl*.cpp). В списке openxray-android этих файлов
    # нет — там ровно те же замены.
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*HW\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*HWCaps\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*SH_RT\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*dxApplicationRender\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*dxConsoleRender\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*dxRenderDeviceRender\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*gifPlayer\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*r__screenshot\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*uber_deffer\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*Blender_BmmD\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*Blender_Editor_Selection\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*Blender_Editor_Wire\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*Blender_detail_still\.cpp$")
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*Example_of_ok_renderphase\.cpp$")
    # XR_MONOLITH_PORT: Blender_BmmD.cpp использует константу B_BmmD, которой
    # нет ни в одном заголовке движка (мёртвый код из старой ветки блендеров).
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*Blender_BmmD\\.cpp$")
    # Blender_detail_still.cpp использует константу B_DETAIL, которой нет
    # ни в одном заголовке движка (мёртвый код из старой ветки блендеров).
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*Blender_detail_still\\.cpp$")
    # Blender_Editor_Selection.cpp использует константы, которых нет в движке (мёртвый код).
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*Blender_Editor_Selection\\.cpp$")
    # Blender_Editor_Wire.cpp использует константы, которых нет в движке (мёртвый код).
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*Blender_Editor_Wire\\.cpp$")
    # Blender_Screen_SET.cpp использует константы, которых нет в движке (мёртвый код).
    list(FILTER XRRENDER_SOURCES EXCLUDE REGEX ".*Blender_Screen_SET\\.cpp$")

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
