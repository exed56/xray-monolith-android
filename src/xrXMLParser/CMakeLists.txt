# src/xrXMLParser/CMakeLists.txt
# XML-парсер движка

file(GLOB XRXMLPARSER_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRXMLPARSER_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

add_library(xrXMLParser SHARED ${XRXMLPARSER_SOURCES} ${XRXMLPARSER_HEADERS})

target_include_directories(xrXMLParser PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrXMLParser PUBLIC
    xrCore
)

set_target_properties(xrXMLParser PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrXMLParser"
)
