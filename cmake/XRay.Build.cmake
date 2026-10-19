# XRay.Build.cmake
# Основные настройки сборки X-Ray Monolith

# Настройки компилятора
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

# Флаги компилятора
if (MSVC)
    add_compile_options(/W3 /EHsc /MP)
else()
    add_compile_options(-Wall -Wextra -Wno-unused-parameter)
    # XR_MONOLITH_PORT: движок активно использует __declspec (dllimport/
    # dllexport/noreturn/align) — MSVC-расширение. NDK r27 почему-то не
    # включает его по умолчанию для C++, хотя сам clang его понимает.
    add_compile_options(-fdeclspec)
endif()

# Определения для Android
if (ANDROID)
    add_definitions(-D__ANDROID__)
    add_definitions(-DANDROID)
    add_definitions(-DXR_PLATFORM_ANDROID)
    add_definitions(-DXR_PLATFORM_POSIX)
endif()

# Конфигурационные маркеры (Platform.hpp требует один из DEBUG/MIXED/NDEBUG)
if (CMAKE_BUILD_TYPE MATCHES Debug)
    add_definitions(-DDEBUG -D_DEBUG)
elseif (CMAKE_BUILD_TYPE MATCHES RelWithDebInfo)
    add_definitions(-DMIXED)
else()
    add_definitions(-DNDEBUG)
endif()

# LuaJIT
if (XRAY_USE_LUAJIT)
    add_definitions(-DUSE_LUAJIT)
endif()

# GLES
if (XRAY_USE_GLES)
    add_definitions(-DXRAY_USE_GLES)
    add_definitions(-DUSE_OPENGL_ES)
endif()
