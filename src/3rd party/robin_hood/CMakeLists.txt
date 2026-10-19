# src/3rd party/robin_hood/CMakeLists.txt
# Robin Hood hashing библиотека

file(GLOB ROBIN_HOOD_SOURCES "*.cpp")
file(GLOB ROBIN_HOOD_HEADERS "*.h" "*.hpp")

add_library(robin_hood SHARED ${ROBIN_HOOD_SOURCES} ${ROBIN_HOOD_HEADERS})

target_include_directories(robin_hood PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

set_target_properties(robin_hood PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "robin_hood"
)
