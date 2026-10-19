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

    set(XRAY_MODULES
        xrCDB
        xrParticles
        xrSound
        xrPhysics
        xrServerEntities
        xrNetServer
        xrXMLParser
        xrEngine
        xrGame
    )

    set(XRAY_SOURCES "")
    foreach(_m IN LISTS XRAY_MODULES)
        file(GLOB _srcs CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/${_m}/*.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/${_m}/*/*.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/${_m}/*/*/*.cpp"
        )
        # Windows-only файлы
        list(FILTER _srcs EXCLUDE REGEX ".*_win32\\.cpp$")
        list(FILTER _srcs EXCLUDE REGEX ".*_windows\\.cpp$")
        list(FILTER _srcs EXCLUDE REGEX ".*borland.*")
        list(APPEND XRAY_SOURCES ${_srcs})
    endforeach()

    # Модульные исключения (см. соответствующие CMakeLists.txt на Windows)
    # cl_raypick.cpp включает "cl_RAPID.h", которого нет в дереве вообще.
    list(FILTER XRAY_SOURCES EXCLUDE REGEX ".*xrCDB/cl_raypick\\.cpp$")
    # NotificationClient — перечисление устройств вывода через WASAPI.
    list(FILTER XRAY_SOURCES EXCLUDE REGEX ".*xrSound/NotificationClient\\.cpp$")
    # dcTriListCollider.cpp уже #include-ится из dTriList.cpp (ради инлайна).
    list(FILTER XRAY_SOURCES EXCLUDE REGEX ".*xrPhysics/tri-colliderknoopc/dcTriListCollider\\.cpp$")
    # D3D-специфика слоя рендера не нужна под GLES
    list(FILTER XRAY_SOURCES EXCLUDE REGEX ".*Layers/xrRender/.*D3D.*\\.cpp$")
    list(FILTER XRAY_SOURCES EXCLUDE REGEX ".*Layers/xrRender/.*DX10.*\\.cpp$")
    list(FILTER XRAY_SOURCES EXCLUDE REGEX ".*Layers/xrRender/.*dx11.*\\.cpp$")

    # Слои рендера
    file(GLOB XRAY_LAYER_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Layers/xrAPI/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Layers/xrRender/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Layers/xrRenderGL/*.cpp"
    )
    list(APPEND XRAY_SOURCES ${XRAY_LAYER_SOURCES})

    add_library(xrEngine SHARED ${XRAY_SOURCES})

    target_include_directories(xrEngine PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/Common
        ${CMAKE_CURRENT_SOURCE_DIR}/3rd party
        ${CMAKE_CURRENT_SOURCE_DIR}/Include
        ${CMAKE_CURRENT_SOURCE_DIR}/Include/xrAPI
        ${CMAKE_CURRENT_SOURCE_DIR}/Include/xrRender
        ${CMAKE_CURRENT_SOURCE_DIR}/Layers
        ${CMAKE_CURRENT_SOURCE_DIR}/Layers/xrAPI
        ${CMAKE_CURRENT_SOURCE_DIR}/Layers/xrRender
        ${CMAKE_CURRENT_SOURCE_DIR}/Layers/xrRenderGL
        ${CMAKE_CURRENT_SOURCE_DIR}/xrCore
        ${CMAKE_CURRENT_SOURCE_DIR}/xrCDB
        ${CMAKE_CURRENT_SOURCE_DIR}/xrEngine
        ${CMAKE_CURRENT_SOURCE_DIR}/xrGame
        ${CMAKE_CURRENT_SOURCE_DIR}/xrNetServer
        ${CMAKE_CURRENT_SOURCE_DIR}/xrParticles
        ${CMAKE_CURRENT_SOURCE_DIR}/xrPhysics
        ${CMAKE_CURRENT_SOURCE_DIR}/xrServerEntities
        ${CMAKE_CURRENT_SOURCE_DIR}/xrSound
        ${CMAKE_CURRENT_SOURCE_DIR}/xrXMLParser
        ${CMAKE_SOURCE_DIR}/Externals
        ${CMAKE_SOURCE_DIR}/Externals/tracy/public
    )

    target_link_libraries(xrEngine PUBLIC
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