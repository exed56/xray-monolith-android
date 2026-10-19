# src/3rd party/OpenAL-new/CMakeLists.txt
# OpenAL аудио библиотека

file(GLOB OPENAL_SOURCES "*.cpp")
file(GLOB OPENAL_HEADERS "*.h" "*.hpp")

add_library(OpenAL SHARED ${OPENAL_SOURCES} ${OPENAL_HEADERS})

target_include_directories(OpenAL PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_target_properties(OpenAL PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "OpenAL"
)
