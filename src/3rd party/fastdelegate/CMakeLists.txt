# src/3rd party/fastdelegate/CMakeLists.txt
# FastDelegate библиотека

file(GLOB FASTDELEGATE_SOURCES "*.cpp")
file(GLOB FASTDELEGATE_HEADERS "*.h" "*.hpp")

add_library(fastdelegate SHARED ${FASTDELEGATE_SOURCES} ${FASTDELEGATE_HEADERS})

target_include_directories(fastdelegate PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

set_target_properties(fastdelegate PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "fastdelegate"
)
