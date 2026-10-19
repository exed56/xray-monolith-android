# On-device texture preparation. libtexprep converts the game's DDS textures
# into ASTC 4x4 KTX containers so the GLES renderer can upload them without a
# CPU decode of the DXT data. It is started by the launcher (TexPrepActivity)
# before the game itself is launched; tools/convert_gamedata.py does the same
# job on a PC.
#
# Only built for Android: the library links the engine's file system to read
# the game archives, and it exists purely for the launcher's benefit.

# --- Arm astc-encoder (vendored in Externals/astcenc) -----------------------
# Compiled straight from source instead of add_subdirectory: upstream's
# CMakeLists is built around user facing options (command line tool, unit
# tests, ISA selection) that this build does not need. The codec itself is a
# plain C++14 library with no dependencies.
set(ASTCENC_SOURCE_DIR "${CMAKE_SOURCE_DIR}/Externals/astcenc/Source")

add_library(astcenc STATIC
    "${ASTCENC_SOURCE_DIR}/astcenc_averages_and_directions.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_block_sizes.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_color_quantize.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_color_unquantize.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_compress_symbolic.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_compute_variance.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_decompress_symbolic.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_diagnostic_trace.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_entry.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_find_best_partitioning.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_ideal_endpoints_and_weights.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_image.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_integer_sequence.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_mathlib.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_mathlib_softfloat.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_partition_tables.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_percentile_tables.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_pick_best_endpoint_format.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_quantization.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_symbolic_physical.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_weight_align.cpp"
    "${ASTCENC_SOURCE_DIR}/astcenc_weight_quant_xfer_tables.cpp"
)

target_include_directories(astcenc
    PUBLIC
    "${ASTCENC_SOURCE_DIR}"
)

# NEON is guaranteed on arm64 and available on all 32 bit ARM cores that can
# run the engine; other ABIs use the scalar path.
if (ANDROID_ABI STREQUAL "arm64-v8a" OR ANDROID_ABI STREQUAL "armeabi-v7a")
    target_compile_definitions(astcenc
        PRIVATE
        ASTCENC_NEON=1
        ASTCENC_SSE=0
        ASTCENC_AVX=0
        ASTCENC_POPCNT=0
        ASTCENC_F16C=0
    )
else()
    target_compile_definitions(astcenc
        PRIVATE
        ASTCENC_NEON=0
        ASTCENC_SSE=0
        ASTCENC_AVX=0
        ASTCENC_POPCNT=0
        ASTCENC_F16C=0
    )
endif()

# Same floating point settings as upstream: precise model, no contraction, so
# the produced blocks do not depend on the compiler.
target_compile_options(astcenc
    PRIVATE
    -ffp-model=precise
    -ffp-contract=off
    -fno-strict-aliasing
)

# --- libtexprep -------------------------------------------------------------
add_library(texprep SHARED
    jni_bridge.cpp
    texprep.cpp
    texprep.h
    texture_convert.cpp
    texture_convert.h
)

set_target_properties(texprep PROPERTIES
    OUTPUT_NAME "texprep"
    PREFIX "lib"
)

target_include_directories(texprep
    PRIVATE
    "${CMAKE_SOURCE_DIR}/src"
    # XR_MONOLITH_PORT: texprep берёт файловую систему движка, а она тянет
    # заголовки xrCore/xrGame/xrServerEntities.
    "${CMAKE_SOURCE_DIR}/src/xrCore"
    "${CMAKE_SOURCE_DIR}/src/xrGame"
    "${CMAKE_SOURCE_DIR}/src/xrServerEntities"
    "${CMAKE_SOURCE_DIR}/src/Common"
    "${CMAKE_SOURCE_DIR}/src/Include"
    "${CMAKE_SOURCE_DIR}/Externals"
    "${CMAKE_SOURCE_DIR}/Externals/gli"
    "${CMAKE_SOURCE_DIR}/Externals/gli/external"
    "${CMAKE_SOURCE_DIR}/src/Layers/xrRenderGL"
)

target_link_libraries(texprep
    PRIVATE
    xrCore
    astcenc
    log
    android
)

if (BUILD_SHARED_LIBS)
    install(TARGETS texprep LIBRARY
        DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    )
endif()
