# src/xrXMLParser/CMakeLists.txt
# XML-парсер движка

file(GLOB XRXMLPARSER_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRXMLPARSER_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

add_library(xrXMLParser_obj OBJECT ${XRXMLPARSER_SOURCES} ${XRXMLPARSER_HEADERS})

target_include_directories(xrXMLParser_obj PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrXMLParser_obj PUBLIC
    xrCore
)

# XR_MONOLITH_PORT: OBJECT-библиотека — PREFIX/OUTPUT_NAME неприменимы,
# промежуточные .o собирает общая библиотека xrEngine.

