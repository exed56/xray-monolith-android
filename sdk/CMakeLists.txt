# sdk/CMakeLists.txt — загрузчик OpenGL/GLES (glad).
#
# XR_MONOLITH_PORT: в openxray загрузчик glad собирается отдельной
# библиотекой и линкуется с движком. В нашем дереве каталог sdk/ был
# только с заголовками — из-за этого линковщик не находил функции
# glad_glCreateProgram, glad_glGetProgramiv и т.д.
add_library(glad STATIC
    include/glad/gl.c
)

target_include_directories(glad PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/glad"
)

set_target_properties(glad PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 11
)
