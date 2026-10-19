# src/Layers/CMakeLists.txt
# Слои рендеринга X-Ray Monolith

# Межслойные интерфейсы (реальный модуль: IRender_interface, factory registration)
add_subdirectory(xrAPI)

# Общий рендер (DS-graph, сектора, шейдерные менеджеры)
add_subdirectory(xrRender)

# OpenGL ES рендер для Android
if (ANDROID AND XRAY_USE_GLES)
    add_subdirectory(xrRenderGL)
endif()

# DirectX-рендереры — только Windows (апстрим-таргеты)
if (WIN32)
    if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/xrRenderPC_R1/CMakeLists.txt")
        add_subdirectory(xrRenderPC_R1)
    endif()
    add_subdirectory(xrRenderDX9)
    add_subdirectory(xrRenderDX10)
endif()
