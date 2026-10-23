cmake_minimum_required(VERSION 3.22)

# Старые сторонние зависимости (ogg 1.3.5, lzo 2.10) требуют cmake по старым политикам
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(PreProjectInit)

calculate_xray_build_id(XRAY_BUILD_ID)
project(Monolith
    DESCRIPTION "X-Ray Monolith (Anomaly) - Android port"
    VERSION 1.5.3.${XRAY_BUILD_ID}
    HOMEPAGE_URL "https://github.com/themrdemonized/xray-monolith"
    LANGUAGES CXX C
)

option(BUILD_SHARED_LIBS "Build shared libraries" ON)
option(XRAY_USE_LUAJIT "Use LuaJIT" ON)
option(XRAY_USE_ASAN "Use AddressSanitizer" OFF)
option(XRAY_ENABLE_TRACY "Enable tracy profiler" OFF)
option(XRAY_ENABLE_GL_ERROR_CHECK "Check every GL call with glGetError" OFF)
option(XRAY_USE_GLES "Use OpenGL ES (3.2) renderer backend" ON)

include(XRay.Build)
include(XRay.Packaging)
include(XRay.Android)

if (ANDROID AND CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a")
    string(APPEND CMAKE_SHARED_LINKER_FLAGS " -Wl,-z,max-page-size=16384")
    string(APPEND CMAKE_EXE_LINKER_FLAGS " -Wl,-z,max-page-size=16384")
endif()

# XR_MONOLITH_PORT: luabind — форк monolith (ForserX/luabind-latest) из
# src/3rd party, а не openxray-версия из Externals. Форк добавил
# luabind::functor и другое API, на котором написан весь скриптовый слой.
# Подключаем ДО Externals: там стоит проверка наличия таргета xrLuabind.
if (ANDROID)
    add_subdirectory("src/3rd party/luabind")
    # XR_MONOLITH_PORT: giflib (анимированные GIF-иконки интерфейса) —
    # в Windows-сборке он попадал в общий список src/3rd party, который на
    # Android не добавляется.
    add_subdirectory("src/3rd party/giflib")
    # XR_MONOLITH_PORT: lua-extensions (lua_extensions, LuaSocket, LuaMarshal,
    # LuaFileSystem, LuaPanda). На Windows этот каталог собирался проектом
    # lua_extensions.vcxproj, а движок (src/xrServerEntities/script_storage.cpp)
    # вызывает его символы luaopen_lua_extensions / luaopen_socket_core_init /
    # pdebug_init_init. В Android-сборке каталог src/3rd party в CMake не
    # добавляется, поэтому эти символы были неопределёнными при линковке
    # libxrEngine.so.
    add_subdirectory("src/3rd party/lua-extensions")
endif()

# XR_MONOLITH_PORT: src/3rd party (fast_dynamic_cast, lua-extensions, serial и
# прочее) нужен не только модулям движка, но и внешним (xrLuaFix, texprep).
# include_directories в src/CMakeLists.txt на них не распространяется, поэтому
# задаём путь на уровне корня.
# XR_MONOLITH_PORT: в дереве есть старая копия gli в примерах optick
# (src/3rd party/optick-git/samples/WindowsVulkan/gli). Каталог src/3rd party
# в include-путях идёт раньше Externals/gli, и подключается именно старая
# копия — она не собирается clang'ом (неявные int->enum в таблице
# форматов). Поэтому пути к gli задаём раньше src/3rd party.
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/Externals/gli")
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/Externals/gli/external")

include_directories("${CMAKE_CURRENT_SOURCE_DIR}/src/3rd party")

# XR_MONOLITH_PORT: imgui и tracy нужны заголовками, которые подключаются
# из разных модулей (xrEngine/Render.h -> imgui.h, xrCore/xrCore.h ->
# tracy/Tracy.hpp). В openxray пути заданы на уровне отдельных модулей,
# но там Render.h не включается из xrCore/xrCDB.
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/Externals/imgui")
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/Externals/tracy/public")

# XR_MONOLITH_PORT: загрузчик GL/GLES (glad) — нужен слою рендера.
add_subdirectory(sdk)
add_subdirectory(Externals)
add_subdirectory(src)

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/res/CMakeLists.txt")
    add_subdirectory(res)
endif()

if (NOT ANDROID AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/misc/CMakeLists.txt")
    add_subdirectory(misc)
endif()

if (ANDROID)
    set(_all_oxr_targets
        xrCore xrAPI xrEngine xrRender_GL xrGame xrPhysics
        xrUICore xrScriptEngine xrSound xrAICore xrCDB
        xrLuaJIT xrLuabind xrNetServer xrODE xrOPCODE
        xrParticles xrMaterialSystem xrGameSpy xrImGui
        SDL2 main OpenAL
    )
    foreach(_target IN LISTS _all_oxr_targets)
        if (TARGET ${_target})
            set_target_properties(${_target} PROPERTIES PREFIX "lib")
        endif()
    endforeach()
endif()
