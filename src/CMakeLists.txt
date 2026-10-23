# src/CMakeLists.txt
# Сборка исходного кода X-Ray Monolith (Android-порт)

# XR_MONOLITH_PORT: каталог с совместимыми заголовками (windows.h, tbb/*) должен
# идти ПЕРЕД src/3rd party, иначе #include <tbb/parallel_for.h> попадёт в
# Intel oneTBB, чью рантайм-библиотеку мы не собираем (есть только заголовки).
if (ANDROID)
    include_directories("${CMAKE_CURRENT_SOURCE_DIR}/Common/compat")
endif()

# Пути с пробелами: fast_dynamic_cast и пр. живут в "3rd party"
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/3rd party")

# Common — там Platform.hpp/PlatformLinux.inl. Нужен всем модулям: без него
# ни xrCore_platform.h, ни типы Win32 (DWORD/HANDLE/CRITICAL_SECTION/...)
# недоступны ни в физике, ни в рендере, ни в UI.
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/Common")

# Зависимости Windows-сборки (на Android не собираются)
if (NOT ANDROID)
    add_subdirectory("3rd party")
endif()


# ---------------------------------------------------------------------------
# XR_MONOLITH_PORT: на Android весь движок собирается в ОДНУ shared-библиотеку.
#
# Модули X-Ray образуют циклические зависимости: xrEngine <-> xrGame,
# xrPhysics <-> xrServerEntities, xrSound -> xrEngine. На Windows это работало
# за счёт импортов между DLL (одна DLL может импортировать символ из другой,
# которая её ещё не видела). В ELF с -Wl,--no-undefined так нельзя: линкер
# требует определения каждого символа, а CMake отказывается строить цикл
# зависимостей между shared-библиотеками.
#
# Поэтому на Android все модули движка — один таргет. Внутренние ссылки
# (Render <-> RenderFactoryImpl, Console <-> CConsole, SPHNetState <->
# IPHCapture и т.д.) при этом не ограничены ничем.
# ---------------------------------------------------------------------------
if (ANDROID)

    # XR_MONOLITH_PORT: xrCore остаётся отдельной библиотекой — это базовый
    # модуль, от которого зависят все остальные, и в нём нет циклических
    # ссылок. Всё, что выше по графу, сливается в xrEngine.
    add_subdirectory(xrCore)

    # Модули движка — OBJECT-библиотеки (см. tools/make_object_libs.py).
    # У каждой свои include-пути, первым идёт её собственный каталог: тогда
    # #include "stdafx.h" разрешается в precompiled header именно этого
    # модуля, а не в тот, что стоит раньше в общем списке.
    add_subdirectory(xrCDB)
    add_subdirectory(xrParticles)
    add_subdirectory(xrSound)
    add_subdirectory(xrPhysics)
    add_subdirectory(xrServerEntities)
    add_subdirectory(xrNetServer)
    add_subdirectory(xrXMLParser)
    add_subdirectory(xrEngine)
    add_subdirectory(xrGame)
    add_subdirectory(Layers)

    add_library(xrEngine SHARED)
    target_link_libraries(xrEngine PRIVATE
        glad
        xrGifLib
        # XR_MONOLITH_PORT: расширения Lua (lua_extensions + LuaSocket +
        # LuaPanda). Даёт luaopen_lua_extensions / luaopen_socket_core_init /
        # pdebug_init_init, на которые ссылается
        # src/xrServerEntities/script_storage.cpp.
        xrLuaExtensions
        xrCDB_obj
        xrParticles_obj
        xrSound_obj
        xrPhysics_obj
        xrServerEntities_obj
        xrNetServer_obj
        xrXMLParser_obj
        xrEngine_obj
        xrGame_obj
        xrRender_obj
        xrRenderGL_obj
        xrRenderPC_GL_obj
        xrCore
        xrODE
        xrImGui
        xrLuaJIT
        xrLuabind
        OpenAL::OpenAL
        Ogg::Ogg
        Vorbis::Vorbis
        Vorbis::VorbisFile
        Theora::Theora
        SDL2::SDL2
    )
    target_compile_definitions(xrEngine PRIVATE
        ENGINE_BUILD
        XRGAME_EXPORTS
        XRRENDER_EXPORTS
    )
    set_target_properties(xrEngine PROPERTIES
        PREFIX "lib"
        OUTPUT_NAME "xrEngine"
    )

else()

    # Основные библиотеки движка (Windows-структура, без циклов)
    add_subdirectory(xrCore)
    add_subdirectory(xrEngine)
    add_subdirectory(xrGame)
    add_subdirectory(Layers)
    add_subdirectory(xrCDB)
    add_subdirectory(xrPhysics)
    add_subdirectory(xrParticles)
    add_subdirectory(xrSound)
    add_subdirectory(xrNetServer)
    add_subdirectory(xrServerEntities)
    add_subdirectory(xrXMLParser)

endif()

# Точка входа libmain.so (SDLActivity ищет SDL_main именно здесь)
if (ANDROID)
    add_subdirectory(xr_3da)
endif()

# Утилиты (texprep — только Android)
add_subdirectory(utils)