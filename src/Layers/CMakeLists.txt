# src/Layers/CMakeLists.txt
# Слои рендеринга X-Ray Monolith

# XR_MONOLITH_PORT: на Android xrAPI и xrRender собираются в ОДНУ библиотеку.
#
# Модули ссылаются друг на друга: xrAPI экспортирует глобалы Render/DRender/
# UIRender, а xrRender (dxRenderFactory.cpp) определяет RenderFactoryImpl,
# на который xrAPI ставит RenderFactory. На Windows это работало как циклический
# импорт между DLL. В ELF с -Wl,--no-undefined такая циклическая ссылка не
# собирается: ld.lld требует, чтобы символ был определён.
#
# Поэтому на Android:
#   * xrRender — реальная shared-библиотека, включающая исходники обоих модулей;
#   * xrAPI — INTERFACE-библиотека (только include-пути), чтобы зависимости
#     в CMake остались как были.
if (ANDROID)
    add_subdirectory(xrRender)
    # XR_MONOLITH_PORT: GL-бэкенд. В openxray-android это одна библиотека
    # xrRender_GL = общий слой xrRender + GL-замены (xrRenderGL) + точка входа
    # (xrRenderPC_GL). Здесь разнесено на три OBJECT-библиотеки, но набор
    # файлов и порядок сборки — тот же.
    if (XRAY_USE_GLES)
        add_subdirectory(xrRenderGL)
        add_subdirectory(xrRenderPC_GL)
    endif()
    add_library(xrAPI INTERFACE)
    target_include_directories(xrAPI INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/xrAPI"
        "${CMAKE_CURRENT_SOURCE_DIR}/../Include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../Include/xrAPI"
    )
    target_link_libraries(xrAPI INTERFACE xrCore)
else()
    # Межслойные интерфейсы (реальный модуль: IRender_interface, factory registration)
    add_subdirectory(xrAPI)

    # Общий рендер (DS-graph, сектора, менеджеры шейдеров)
    add_subdirectory(xrRender)
endif()

# OpenGL ES рендер для Android
if (ANDROID AND XRAY_USE_GLES AND NOT WIN32)
    # уже добавлено выше (xrRenderGL, xrRenderPC_GL)
endif()

# DirectX-рендереры — только Windows (апстрим-таргеты)
if (WIN32)
    if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/xrRenderPC_R1/CMakeLists.txt")
        add_subdirectory(xrRenderPC_R1)
    endif()
    add_subdirectory(xrRenderDX9)
    add_subdirectory(xrRenderDX10)
endif()