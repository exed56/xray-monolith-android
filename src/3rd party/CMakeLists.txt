# src/3rd party/CMakeLists.txt
# Внешние библиотеки X-Ray Monolith

# Сторонние библиотеки, которые нужно собрать для Android
add_subdirectory(fastdelegate)
add_subdirectory(robin_hood)
add_subdirectory(luabind)

# OpenAL
add_subdirectory(OpenAL-new)

# XR_MONOLITH_PORT: giflib нужен и на Android — интерфейс грузит анимированные
# GIF-иконки (xrEngine/GIFResource.cpp). На Windows он попадал в общий список.
add_subdirectory(giflib)

# Остальные библиотеки только для Windows
if (WIN32)
    add_subdirectory(DXERR)
    add_subdirectory(NVTT)
    add_subdirectory(discord)
    add_subdirectory(reshade)
    add_subdirectory(tbb)
    add_subdirectory(icu)
    add_subdirectory(cximage)
    add_subdirectory(giflib)
    add_subdirectory(stackwalker)
    add_subdirectory(optick)
    add_subdirectory(optick-git)
    add_subdirectory(crypto)
    add_subdirectory(fast_dynamic_cast)
    add_subdirectory(lua-extensions)
    add_subdirectory(serial)
endif()
