# src/Layers/xrAPI/CMakeLists.txt
# Межслойные API движка

file(GLOB XRAPI_SOURCES CONFIGURE_DEPENDS "*.cpp")

add_library(xrAPI SHARED ${XRAPI_SOURCES})

target_include_directories(xrAPI PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

target_link_libraries(xrAPI PUBLIC
    xrCore
)

if (ANDROID)
    target_compile_definitions(xrAPI PRIVATE XRAPI_EXPORTS)
endif()

set_target_properties(xrAPI PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrAPI"
)
