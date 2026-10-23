# src/Layers/xrRenderGL/CMakeLists.txt
# XR_MONOLITH_PORT: GL-замены D3D-файлов рендера (gl*.cpp). Перенесены
# из openxray-android без изменений.


set(xrRenderGL_obj_FILES
    Blender_Recorder_GL.cpp
    CommonTypes.h
    glBufferUtils.cpp
    glDetailManager_VS.cpp
    glHW.cpp
    glHW.h
    glHWCaps.cpp
    glR_Backend_Runtime.h
    glResourceManager_Resources.cpp
    glResourceManager_Scripting.cpp
    glSH_RT.cpp
    glSH_Texture.cpp
    glState.cpp
    glState.h
    glStateUtils.cpp
    glStateUtils.h
    glTexture.cpp
    glTextureUtils.cpp
    glTextureUtils.h
    glr_constants.cpp
    glr_constants_cache.h
    glr_screenshot.cpp
)

add_library(xrRenderGL_obj OBJECT ${xrRenderGL_obj_FILES})

target_include_directories(xrRenderGL_obj PUBLIC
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
target_compile_definitions(xrRenderGL_obj PUBLIC USE_OGL RENDER_NAMESPACE=render_gl)
target_compile_options(xrRenderGL_obj PUBLIC -include "${CMAKE_SOURCE_DIR}/src/Layers/xrRenderPC_GL/stdafx.h")

# XR_MONOLITH_PORT: SDL2 нужен для SDL_opengl.h / SDL_opengl_glext.h в PCH
# слоя рендера, glad — для загрузчика GLES.
target_link_libraries(xrRenderGL_obj PUBLIC SDL2::SDL2)
