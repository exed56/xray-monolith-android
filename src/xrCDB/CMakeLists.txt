# src/xrCDB/CMakeLists.txt
# Коллизии/пространственные запросы

file(GLOB XRCDB_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRCDB_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

if (ANDROID)
    list(FILTER XRCDB_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    # cl_raypick.cpp включает "cl_RAPID.h", которого нет в дереве вообще —
    # заголовок удалён, а файл остался в xrCDB.vcxproj. Мёртвый код.
    list(FILTER XRCDB_SOURCES EXCLUDE REGEX ".*cl_raypick\\.cpp$")
    list(FILTER XRCDB_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

add_library(xrCDB_obj OBJECT ${XRCDB_SOURCES} ${XRCDB_HEADERS})

target_include_directories(xrCDB_obj PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

# XR_MONOLITH_PORT: sse2neon — OPCODE целиком написан на _mm_* примитивах
if (ANDROID)
    target_include_directories(xrCDB_obj PUBLIC
        ${CMAKE_SOURCE_DIR}/Externals
    )
endif()

target_link_libraries(xrCDB_obj PUBLIC
    xrCore
)
# XR_MONOLITH_PORT: Externals/OPCODE — дубликат. Вендоренная копия OPCODE уже
# лежит в src/xrCDB (22 файла OPC_*.cpp) и её собирает xrCDB через file(GLOB).

# XR_MONOLITH_PORT: OBJECT-библиотека — PREFIX/OUTPUT_NAME неприменимы,
# промежуточные .o собирает общая библиотека xrEngine.

