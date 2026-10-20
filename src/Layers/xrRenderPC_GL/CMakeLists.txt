# src/Layers/xrRenderPC_GL/CMakeLists.txt
# XR_MONOLITH_PORT: GLES-таргет рендера, перенесённый из openxray-android.
#
# В openxray-android это единая библиотека xrRender_GL: общий слой xrRender
# (104 файла), GL-замены (src/Layers/xrRenderGL) и точка входа
# (src/Layers/xrRenderPC_GL). Здесь та же раскладка, но общий слой и GL-замены
# вынесены в отдельные OBJECT-библиотеки, чтобы их можно было
# переиспользовать и для других бэкендов.
#
# Файл xrRender/stdafx.h не используется: PCH слоя — здесь.


set(xrRenderPC_GL_obj_FILES
    gl_rendertarget_accum_direct.cpp
    gl_rendertarget_build_textures.cpp
    gl_rendertarget.h
    gl_rendertarget_phase_combine.cpp
    gl_rendertarget_phase_flip.cpp
    gl_rendertarget_u_set_rt.cpp
    r2_R_sun.cpp
    r2_test_hw.cpp
    rgl_shaders.cpp
    stdafx.cpp
    stdafx.h
    xrRender_GL.cpp
)

add_library(xrRenderPC_GL_obj OBJECT ${xrRenderPC_GL_obj_FILES})

target_include_directories(xrRenderPC_GL_obj PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/src/Layers/xrRender"
    "${CMAKE_SOURCE_DIR}/src/Layers/xrRenderGL"
    "${CMAKE_SOURCE_DIR}/src/Layers/xrRender_R2"
    "${CMAKE_SOURCE_DIR}/src/Include/xrRender"
    "${CMAKE_SOURCE_DIR}/src/Layers/xrAPI"
    "${CMAKE_SOURCE_DIR}/src/Include/xrAPI"
    "${CMAKE_SOURCE_DIR}/sdk/include"
    "${CMAKE_SOURCE_DIR}/sdk/include/DirectXMesh"
    "${CMAKE_SOURCE_DIR}/Externals"
    "${CMAKE_SOURCE_DIR}/Externals/gli"
    "${CMAKE_SOURCE_DIR}/Externals/gli/external"
)

# PCH общего слоя рендера: в openxray это stdafx.h из xrRenderPC_GL,
# он подключается принудительно ко всем TU слоя xrRender.
target_compile_definitions(xrRenderPC_GL_obj PUBLIC USE_OGL)
target_compile_options(xrRenderPC_GL_obj PUBLIC -include "${CMAKE_SOURCE_DIR}/src/Layers/xrRenderPC_GL/stdafx.h")

# XR_MONOLITH_PORT: SDL2 нужен для SDL_opengl.h / SDL_opengl_glext.h в PCH
# слоя рендера, glad — для загрузчика GLES.
target_link_libraries(xrRenderPC_GL_obj PUBLIC SDL2::SDL2)
