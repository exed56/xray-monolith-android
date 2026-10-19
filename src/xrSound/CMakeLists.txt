# src/xrSound/CMakeLists.txt
# Звуковая система (OpenAL)

file(GLOB XRSOUND_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRSOUND_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

if (ANDROID)
    list(FILTER XRSOUND_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRSOUND_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
    # XR_MONOLITH_PORT: NotificationClient — перечисление устройств вывода
    # через WASAPI (IMMNotificationClient). Звук идёт через OpenAL, WASAPI на
    # Android нет.
    list(FILTER XRSOUND_SOURCES EXCLUDE REGEX ".*NotificationClient\\.cpp$")
endif()

add_library(xrSound_obj OBJECT ${XRSOUND_SOURCES} ${XRSOUND_HEADERS})

target_include_directories(xrSound_obj PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrSound_obj PUBLIC
    xrCore
    xrCDB_obj
    OpenAL::OpenAL
    # XR_MONOLITH_PORT: звуковой слой напрямую включает <vorbis/codec.h> и
    # <ogg/...>, поэтому ogg/vorbis нужны и по заголовкам, и по символам.
    # Без них не находится сгенерированный ogg/config_types.h.
    Ogg::Ogg
    Vorbis::Vorbis
    Vorbis::VorbisFile
)

# XR_MONOLITH_PORT: OBJECT-библиотека — PREFIX/OUTPUT_NAME неприменимы,
# промежуточные .o собирает общая библиотека xrEngine.

