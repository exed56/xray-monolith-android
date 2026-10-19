# src/xrCore/CMakeLists.txt
# Ядро движка X-Ray Monolith

file(GLOB XRCORE_SOURCES "*.cpp" "Threading/*.cpp" "Crypto/*.cpp")
file(GLOB XRCORE_HEADERS "*.h" "*.hpp" "Threading/*.h*" "Crypto/*.h*")

# Windows-only файлы не собираем
if (ANDROID)
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*borland.*")
endif()
list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*FileSystem_borland\\.cpp$")
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*FileSystem\\.cpp$")
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*LocatorAPI_Notifications\\.cpp$")
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*ppmd_compressor\\.cpp$")

# Реальные имплементации (после отката заглушек); blackbox/ и FileSystem_borland.cpp
# удалены как Windows-only
add_library(xrCore SHARED ${XRCORE_SOURCES} ${XRCORE_HEADERS})

target_include_directories(xrCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
    ${CMAKE_SOURCE_DIR}/Externals/tracy/public
)

target_link_libraries(xrCore PUBLIC
    ${CMAKE_DL_LIBS}
    LZO::LZO
)

if (ANDROID)
    target_link_libraries(xrCore PUBLIC
        log
        android
        SDL2::SDL2
    )
else()
    target_link_libraries(xrCore PUBLIC
        pthread
        SDL2::SDL2
    )
endif()

set_target_properties(xrCore PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrCore"
)
