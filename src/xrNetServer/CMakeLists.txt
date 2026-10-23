# src/xrNetServer/CMakeLists.txt
# Сеть

file(GLOB XRNETSERVER_SOURCES CONFIGURE_DEPENDS "*.cpp")
file(GLOB XRNETSERVER_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp")

if (ANDROID)
    # XR_MONOLITH_PORT: NET_Client.cpp/NET_Server.cpp — DirectPlay (Windows API),
    # на Android не собираются. Их символы (IPureClient/IPureServer/INetQueue)
    # закрывает NET_Stub.cpp: мультиплеер в порту отключён.
    list(FILTER XRNETSERVER_SOURCES EXCLUDE REGEX ".*NET_Client\\.cpp$")
    list(FILTER XRNETSERVER_SOURCES EXCLUDE REGEX ".*NET_Server\\.cpp$")
    # ip_filter.cpp использует sscanf_s (функция MSVC) — в порту заменена.
    list(FILTER XRNETSERVER_SOURCES EXCLUDE REGEX ".*ip_filter\\.cpp$")
    list(FILTER XRNETSERVER_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRNETSERVER_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
endif()

add_library(xrNetServer_obj OBJECT ${XRNETSERVER_SOURCES} ${XRNETSERVER_HEADERS})

target_include_directories(xrNetServer_obj PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrNetServer_obj PUBLIC
    xrCore
)

# XR_MONOLITH_PORT: OBJECT-библиотека — PREFIX/OUTPUT_NAME неприменимы,
# промежуточные .o собирает общая библиотека xrEngine.

