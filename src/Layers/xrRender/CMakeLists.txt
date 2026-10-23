# src/Layers/xrRender/CMakeLists.txt
# XR_MONOLITH_PORT: общий слой рендера. Список файлов взят из GL-таргета
# openxray-android (src/Layers/xrRenderPC_GL/CMakeLists.txt) — это ровно
# те файлы, которые умеют собираться с GLES-бэкендом.


set(xrRender_obj_FILES
    Animation.cpp
    Animation.h
    AnimationKeyCalculate.h
    Blender.cpp
    Blender.h
    Blender_CLSID.h
    Blender_Recorder.cpp
    Blender_Recorder.h
    Blender_Recorder_R2.cpp
    Blender_Recorder_StandartBinding.cpp
    BufferUtils.h
    ColorMapManager.cpp
    ColorMapManager.h
    # XR_MONOLITH_PORT: заглушки точек входа xrCPU_Pipe (xrBind_PSGP/ttapi_Done) —
    # библиотека xrCPU_Pipe на Android не собирается, а xrEngine их вызывает.
    cpu_pipe_stub.cpp
    D3DUtils.cpp
    D3DUtils.h
    D3DXRenderBase.cpp
    D3DXRenderBase.h
    DetailFormat.h
    DetailManager.cpp
    DetailManager.h
    DetailManager_CACHE.cpp
    DetailManager_Decompress.cpp
    DetailManager_VS.cpp
    DetailManager_soft.cpp
    DetailModel.cpp
    DetailModel.h
    ETextureParams.cpp
    ETextureParams.h
    FBasicVisual.cpp
    FBasicVisual.h
    FHierrarhyVisual.cpp
    FHierrarhyVisual.h
    FLOD.cpp
    FLOD.h
    FProgressive.cpp
    FProgressive.h
    FSkinned.cpp
    FSkinned.h
    FSkinnedTypes.h
    FTreeVisual.cpp
    FTreeVisual.h
    FVF.h
    FVisual.cpp
    FVisual.h
    HOM.h
    HOM_stub.cpp
    HWCaps.h
    IRenderDetailModel.h
    KinematicAnimatedDefs.h
    KinematicsAddBoneTransform.hpp
    LightTrack.cpp
    LightTrack.h
    Light_DB.cpp
    Light_DB.h
    Light_Package.cpp
    Light_Package.h
    Light_Render_Direct.cpp
    Light_Render_Direct.h
    Light_Render_Direct_ComputeXFS.cpp
    ModelPool.cpp
    ModelPool.h
    NvTriStrip.cpp
    NvTriStrip.h
    NvTriStripObjects.cpp
    NvTriStripObjects.h
    PSLibrary.cpp
    PSLibrary.h
    ParticleEffect.cpp
    ParticleEffect.h
    ParticleEffectDef.cpp
    ParticleEffectDef.h
    ParticleGroup.cpp
    ParticleGroup.h
    QueryHelper.h
    R_Backend.cpp
    R_Backend.h
    R_Backend_DBG.cpp
    R_Backend_Runtime.cpp
    R_Backend_Runtime.h
    R_Backend_hemi.cpp
    R_Backend_hemi.h
    R_Backend_tree.cpp
    R_Backend_tree.h
    R_Backend_xform.cpp
    R_Backend_xform.h
    R_DStreams.cpp
    R_DStreams.h
    ResourceManager.cpp
    ResourceManager.h
    ResourceManager_Loader.cpp
    ResourceManager_Reset.cpp
    ResourceManager_Resources.cpp
    ResourceManager_Scripting.cpp
    SH_Atomic.cpp
    SH_Atomic.h
    SH_Constant.cpp
    SH_Constant.h
    SH_Matrix.cpp
    SH_Matrix.h
    SH_RT.h
    SH_Texture.cpp
    SH_Texture.h
    Shader.cpp
    Shader.h
    ShaderResourceTraits.h
    SkeletonAnimated.cpp
    SkeletonAnimated.h
    SkeletonCustom.cpp
    SkeletonCustom.h
    SkeletonRigid.cpp
    SkeletonX.cpp
    SkeletonX.h
    SkeletonXSkinXW.h
    SkeletonXSkinXW_CPP.cpp
    SkeletonXSkinXW_SSE.cpp
    SkeletonXVertRender.h
    Texture.cpp
    TextureDescrManager.cpp
    TextureDescrManager.h
    VertexCache.cpp
    VertexCache.h
    WallmarksEngine.cpp
    WallmarksEngine.h
    blenders/BlenderDefault.cpp
    blenders/BlenderDefault.h
    blenders/Blender_Blur.cpp
    blenders/Blender_Blur.h
    blenders/Blender_BmmD.cpp
    blenders/Blender_BmmD.h
    blenders/Blender_BmmD_deferred.cpp
    blenders/Blender_Editor_Selection.cpp
    blenders/Blender_Editor_Selection.h
    blenders/Blender_Editor_Wire.cpp
    blenders/Blender_Editor_Wire.h
    blenders/Blender_LaEmB.cpp
    blenders/Blender_LaEmB.h
    "blenders/Blender_Lm(EbB).cpp"
    "blenders/Blender_Lm(EbB).h"
    blenders/Blender_Model.cpp
    blenders/Blender_Model.h
    blenders/Blender_Model_EbB.cpp
    blenders/Blender_Model_EbB.h
    blenders/Blender_Model_EbB_deferred.cpp
    blenders/Blender_Particle.cpp
    blenders/Blender_Particle.h
    blenders/Blender_Particle_deferred.cpp
    blenders/Blender_Screen_GRAY.cpp
    blenders/Blender_Screen_GRAY.h
    blenders/Blender_Screen_SET.cpp
    blenders/Blender_Screen_SET.h
    blenders/Blender_Shadow_World.cpp
    blenders/Blender_Shadow_World.h
    blenders/Blender_Vertex.cpp
    blenders/Blender_Vertex.h
    blenders/Blender_Vertex_aref.cpp
    blenders/Blender_Vertex_aref.h
    blenders/Blender_default_aref.cpp
    blenders/Blender_default_aref.h
    blenders/Blender_detail_still.cpp
    blenders/Blender_detail_still.h
    blenders/Blender_detail_still_deferred.cpp
    blenders/Blender_tree.cpp
    blenders/Blender_tree.h
    blenders/Blender_tree_deferred.cpp
    blenders/blender_bloom_build.cpp
    blenders/blender_bloom_build.h
    blenders/blender_combine.cpp
    blenders/blender_combine.h
    blenders/blender_deffer_aref.cpp
    blenders/blender_deffer_aref.h
    blenders/blender_deffer_flat.cpp
    blenders/blender_deffer_flat.h
    blenders/blender_deffer_model.cpp
    blenders/blender_deffer_model.h
    blenders/blender_light_direct.cpp
    blenders/blender_light_direct.h
    blenders/blender_light_direct_cascade.cpp
    blenders/blender_light_direct_cascade.h
    blenders/blender_light_mask.cpp
    blenders/blender_light_mask.h
    blenders/blender_light_occq.cpp
    blenders/blender_light_occq.h
    blenders/blender_light_point.cpp
    blenders/blender_light_point.h
    blenders/blender_light_reflected.cpp
    blenders/blender_light_reflected.h
    blenders/blender_light_spot.cpp
    blenders/blender_light_spot.h
    blenders/blender_luminance.cpp
    blenders/blender_luminance.h
    blenders/blender_ssao.cpp
    blenders/blender_ssao.h
    # XR_MONOLITH_PORT: DX11-специфичный блендер, на Android не нужен
    # blenders/dx11HDAOCSBlender.cpp
    # XR_MONOLITH_PORT: DX11-специфичный блендер, на Android не нужен
    # blenders/dx11HDAOCSBlender.h
    # XR_MONOLITH_PORT: DX11-специфичный блендер, на Android не нужен
    # blenders/dx11MSAABlender.cpp
    # XR_MONOLITH_PORT: DX11-специфичный блендер, на Android не нужен
    # blenders/dx11MSAABlender.h
    # XR_MONOLITH_PORT: DX11-специфичный блендер, на Android не нужен
    # blenders/dx11MinMaxSMBlender.cpp
    # XR_MONOLITH_PORT: DX11-специфичный блендер, на Android не нужен
    # blenders/dx11MinMaxSMBlender.h
    # XR_MONOLITH_PORT: DX11-специфичный блендер, на Android не нужен
    # blenders/dx11RainBlender.cpp
    # XR_MONOLITH_PORT: DX11-специфичный блендер, на Android не нужен
    # blenders/dx11RainBlender.h
    blenders/glMSAABlender.cpp
    blenders/glMinMaxSMBlender.cpp
    blenders/glRainBlender.cpp
    blenders/uber_deffer.cpp
    blenders/uber_deffer.h
    du_box.cpp
    du_box.h
    du_cone.cpp
    du_cone.h
    du_cylinder.cpp
    du_cylinder.h
    du_sphere.cpp
    du_sphere.h
    du_sphere_part.cpp
    du_sphere_part.h
    dxDebugRender.cpp
    dxDebugRender.h
    dxEnvironmentRender.cpp
    dxEnvironmentRender.h
    dxApplicationRender.cpp
    dxApplicationRender.h
    dxStatsRender.cpp
    dxStatsRender.h
    dxFontRender.cpp
    dxFontRender.h
    dxImGuiRender.cpp
    dxImGuiRender.h
    dxLensFlareRender.cpp
    dxLensFlareRender.h
    dxObjectSpaceRender.cpp
    dxObjectSpaceRender.h
    dxParticleCustom.cpp
    dxParticleCustom.h
    dxRainRender.cpp
    dxRainRender.h
    dxRenderFactory.cpp
    dxRenderFactory.h
    dxStatGraphRender.cpp
    dxStatGraphRender.h
    dxThunderboltDescRender.cpp
    dxThunderboltDescRender.h
    dxThunderboltRender.cpp
    dxThunderboltRender.h
    dxUIRender.cpp
    dxUIRender.h
    dxUISequenceVideoItem.cpp
    dxUISequenceVideoItem.h
    dxUIShader.cpp
    dxUIShader.h
    dxWallMarkArray.cpp
    dxWallMarkArray.h
    light.cpp
    light.h
    light_gi.cpp
    light_gi.h
    light_smapvis.cpp
    light_smapvis.h
    light_vis.cpp
    occRasterizer.cpp
    occRasterizer.h
    occRasterizer_core.cpp
    r__dsgraph_build.cpp
    r__dsgraph_render.cpp
    r__dsgraph_render_lods.cpp
    r__dsgraph_types.h
    r__occlusion.cpp
    r__occlusion.h
    r__pixel_calculator.cpp
    r__pixel_calculator.h
    r__sector.cpp
    r__sector.h
    r__sector_detect.cpp
    r__sector_traversal.cpp
    r__sync_point.cpp
    r__sync_point.h
    r_constants.cpp
    r_constants.h
    r_constants_cache.h
    r_sun_cascades.h
    stats_manager.cpp
    stats_manager.h
    tss.h
    tss_def.cpp
    tss_def.h
    xrRender_console.cpp
    xrRender_console.h
    xrStripify.cpp
    xrStripify.h
    xr_effgamma.cpp
    xr_effgamma.h
)

    # XR_MONOLITH_PORT: файлы только для DirectX. В GL-таргете openxray они
    # тоже исключены (см. xrRenderPC_GL/CMakeLists.txt).
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*stats_manager\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Texture\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*SH_Texture\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*ResourceManager_Scripting\\.cpp$")
    # XR_MONOLITH_PORT: блендеры DirectX (в GL-таргете openxray исключены).
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_BmmD\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*BlenderDefault\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_Blur\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_LaEmB\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_Model\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_Model_EbB\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_Particle\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_Screen_GRAY\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_Shadow_World\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_Vertex\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_Vertex_aref\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_default_aref\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_detail_still\\.cpp$")
    list(FILTER xrRender_obj_FILES EXCLUDE REGEX ".*Blender_tree\\.cpp$")
# XR_MONOLITH_PORT: HOM.cpp (отсечение окклюзирующих треугольников) опирается на
# API CDB/TaskRange/xrXRC, которых нет в монолитной версии xrCDB. Это
# оптимизация, без неё рендер работает.

add_library(xrRender_obj OBJECT ${xrRender_obj_FILES})

target_include_directories(xrRender_obj PUBLIC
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
target_compile_definitions(xrRender_obj PUBLIC USE_OGL RENDER_NAMESPACE=render_gl)
target_compile_options(xrRender_obj PUBLIC -include "${CMAKE_SOURCE_DIR}/src/Layers/xrRenderPC_GL/stdafx.h")
