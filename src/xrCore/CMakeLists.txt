# src/xrCore/CMakeLists.txt
# Ядро движка X-Ray Monolith

file(GLOB XRCORE_SOURCES CONFIGURE_DEPENDS "*.cpp"
    "Threading/*.cpp"
    "Crypto/*.cpp"
    "Math/*.cpp"
    "Media/*.cpp"
    "Debug/StackTrace.cpp"
)
file(GLOB XRCORE_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp"
    "Threading/*.h*"
    "Crypto/*.h*"
    "Math/*.h*"
    "Media/*.h*"
    "Debug/StackTrace.h"
)

# Полностью Win32-специфичные файлы: буфер обмена, VirtualQuery/HeapWalk, MSVC intrinsics
if (ANDROID)
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*borland.*")
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*os_clipboard\\.cpp$")
    # XR_MONOLITH_PORT: openxray-версия crypto::xr_dsa (на базе OpenSSL,
    # которого на Android нет) конфликтует с монолитной версией из
    # src/3rd party/crypto — оставляем монолитную (собственная реализация).
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*Crypto/xr_dsa\\.cpp$")
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*Crypto/xr_dsa_signer\\.cpp$")
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*Crypto/xr_dsa_verifyer\\.cpp$")
    # FileSystem.cpp / ppmd_compressor.cpp НЕ исключаем: в них живут EFS_Utils,
    # FileDownload и PrintInfo, на которые ссылается остальной xrCore.
    # Целиком на MSVC API: sal.h, dxerr.h, direct.h
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*xrDebugNew\\.cpp$")
    # ReadDirectoryChangesW + CreateMutex — наблюдение за изменениями ФС
    list(FILTER XRCORE_SOURCES EXCLUDE REGEX ".*LocatorAPI_Notifications\\.cpp$")
endif()

# Реальные имплементации (после отката заглушек); blackbox/ и FileSystem_borland.cpp
# удалены как Windows-only
add_library(xrCore SHARED ${XRCORE_SOURCES} ${XRCORE_HEADERS})

# XR_MONOLITH_PORT: crypto (SHA-1 для проверки дампов конфигов и подписи
# скриншотов). В монолите используется OpenSSL, которого на Android нет —
# здесь своя реализация SHA-1 в src/3rd party/crypto.
target_sources(xrCore PRIVATE
    "${CMAKE_SOURCE_DIR}/src/3rd party/crypto/xr_sha.cpp"
    "${CMAKE_SOURCE_DIR}/src/3rd party/crypto/xr_dsa.cpp"
)


target_include_directories(xrCore PUBLIC
    "${CMAKE_SOURCE_DIR}/src/3rd party/giflib"
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
    ${CMAKE_SOURCE_DIR}/Externals/tracy/public
)

# XR_MONOLITH_PORT: на ARM нужен sse2neon — движок переносит x86-SSE примитивы.
# Include-каталог — Externals/, т.к. код включает "sse2neon/sse2neon.h".
# На x86 этот путь не добавляется, чтобы Windows-сборка его не видела.
if (ANDROID)
    target_include_directories(xrCore PUBLIC
    "${CMAKE_SOURCE_DIR}/src/3rd party/giflib"
        ${CMAKE_SOURCE_DIR}/Externals
    )
    # rt_lzo1x_*.ch — это C-код LZO, который monolith включает в .cpp.
    # В C++17 спецификатор register удалён, clang по умолчанию считает это ошибкой.
    target_compile_options(xrCore PRIVATE -Wno-register)
    # CRC32C: +crc включает ACLE-интринсики __crc32c*, чтобы crc32.cpp считал
    # тем же полиномом Кастаньоли, что и _mm_crc32_* на x86. Полином участвует
    # в валидации .db-архивов и сейвов — подменять его нельзя.
    target_compile_options(xrCore PRIVATE -march=armv8-a+crc)
endif()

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
