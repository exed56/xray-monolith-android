# src/3rd party/giflib/CMakeLists.txt — библиотека GIF (анимированные иконки UI)
#
# XR_MONOLITH_PORT: в монолите giflib вендорится и собирается вместе с
# движком. В нашем дереве исходники лежат здесь, но не собирались — из-за
# этого не хватало функций DGifOpen/DGifGetImageDesc и т.д.
add_library(xrGifLib STATIC
    dgif_lib.c
    egif_lib.c
    gifalloc.c
    gif_err.c
    gif_font.c
    gif_hash.c
    openbsd-reallocarray.c
)

target_include_directories(xrGifLib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

set_target_properties(xrGifLib PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 11
)
