# src/3rd party/lua-extensions/CMakeLists.txt
# Расширения Lua монолита: lua_extensions, LuaSocket, LuaFileSystem,
# LuaMarshal и отладочный модуль LuaPanda (pdebug).
#
# XR_MONOLITH_PORT: на Windows этот каталог собирался проектом
# lua_extensions.vcxproj, а движок (src/xrServerEntities/script_storage.cpp)
# обращался к его символам:
#   luaopen_lua_extensions()  — точка входа расширений,
#   luaopen_socket_core_init() — обёртка над luaopen_socket_core (LuaSocket),
#   pdebug_init_init()        — обёртка над pdebug_init (LuaPanda).
#
# В Android-сборке каталог "src/3rd party" в CMake не добавляется
# (см. src/CMakeLists.txt: add_subdirectory("3rd party") только для
# Windows), поэтому эти три символа оказывались неопределёнными при
# линковке libxrEngine.so.
#
# Собираем статической библиотекой и подключаем к xrEngine
# (см. src/CMakeLists.txt, target_link_libraries(xrEngine ...)).
#
# XR_MONOLITH_PORT: набор файлов повторяет lua_extensions.vcxproj. Не
# собираются LibMath.cpp / LibStr.cpp / LibTab.cpp (это старые дубли
# script_additional_libs.cpp, они же подключают несуществующий
# ../LuaJIT-1.1.8/etc/lua.hpp), а также keyboard.cpp / Logger.cpp
# (Win32 API).

set(LUAEXT_SOURCES
    base.cpp
    script_additional_libs.cpp
    luapanda.cpp
    lfs.c
    lmarshal.c
    luasocket/auxiliar.c
    luasocket/buffer.c
    luasocket/compat.c
    luasocket/except.c
    luasocket/inet.c
    luasocket/io.c
    luasocket/luasocket.c
    luasocket/mime.c
    luasocket/options.c
    luasocket/select.c
    luasocket/tcp.c
    luasocket/timeout.c
    luasocket/udp.c
)

# XR_MONOLITH_PORT: бэкенд сокетов. На Windows это wsocket.c (WinSock),
# на POSIX (Android/Linux) — usocket.c. Файлы unix.c / unixdgram.c /
# unixstream.c не нужны: они дают модуль "socket.unix", который в
# монолите не используется.
if (WIN32)
    list(APPEND LUAEXT_SOURCES luasocket/wsocket.c)
else()
    list(APPEND LUAEXT_SOURCES luasocket/usocket.c)
endif()

add_library(xrLuaExtensions STATIC ${LUAEXT_SOURCES})

target_include_directories(xrLuaExtensions
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    # XR_MONOLITH_PORT: заголовки LuaJIT 2.0 берём из luajit-2 — именно их
    # подключают luapanda.h (../luajit-2/src/lua.h) и форк luabind
    # (src/3rd party/luabind). Публичный API LuaJIT 2.0 и 2.1 совместим,
    # а рантайм — Externals/LuaJIT (xrLuaJIT).
    ${CMAKE_CURRENT_SOURCE_DIR}/../luajit-2/src
)

target_link_libraries(xrLuaExtensions PUBLIC xrLuaJIT)

set_target_properties(xrLuaExtensions PROPERTIES
    PREFIX ""
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 11
)
