# src/Include/CMakeLists.txt
# Заголовочные файлы X-Ray Monolith

add_library(Include INTERFACE)

target_include_directories(Include INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)
