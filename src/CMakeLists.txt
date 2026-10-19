# src/CMakeLists.txt
# Сборка исходного кода X-Ray Monolith (Android-порт)

# Пути с пробелами: fast_dynamic_cast и пр. живут в "3rd party"
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/3rd party")

# Зависимости Windows-сборки (на Android не собираются)
if (NOT ANDROID)
    add_subdirectory("3rd party")
endif()

# Основные библиотеки движка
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

# Точка входа libmain.so (SDLActivity ищет SDL_main именно здесь)
if (ANDROID)
    add_subdirectory(xr_3da)
endif()

# Утилиты (texprep — только Android)
add_subdirectory(utils)
