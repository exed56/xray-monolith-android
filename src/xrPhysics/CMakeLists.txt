# src/xrPhysics/CMakeLists.txt
# Физика X-Ray Monolith

file(GLOB XRPHYSICS_SOURCES CONFIGURE_DEPENDS "*.cpp"
    "dcylinder/*.cpp"
    "tri-colliderknoopc/*.cpp"
)
file(GLOB XRPHYSICS_HEADERS CONFIGURE_DEPENDS "*.h" "*.hpp"
    "dcylinder/*.h"
    "tri-colliderknoopc/*.h"
)

if (ANDROID)
    list(FILTER XRPHYSICS_SOURCES EXCLUDE REGEX ".*_win32\\.cpp$")
    list(FILTER XRPHYSICS_SOURCES EXCLUDE REGEX ".*_windows\\.cpp$")
    list(FILTER XRPHYSICS_SOURCES EXCLUDE REGEX "knoopc")
    list(FILTER XRPHYSICS_HEADERS EXCLUDE REGEX "knoopc")
    # dcTriListCollider.cpp уже #include-ится из dTriList.cpp (ради инлайна),
    # поэтому отдельный объект даёт дубли символов. В xrPhysics.vcxproj он
    # тоже помечен ExcludedFromBuild.
    list(FILTER XRPHYSICS_SOURCES EXCLUDE REGEX ".*dcTriListCollider\\.cpp$")
endif()

# XR_MONOLITH_PORT: коллайдер tri-colliderknoopc требует GMLibrary из ODE
# (её нет в порте), поэтому исключаем. Символ dTriListClass, на который
# ссылается Physical.cpp, определяется в Physics_stub.cpp.

add_library(xrPhysics_obj OBJECT ${XRPHYSICS_SOURCES} ${XRPHYSICS_HEADERS})

target_include_directories(xrPhysics_obj PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrPhysics_obj PUBLIC
    xrCore
    xrODE
    xrCDB_obj
)

# XR_MONOLITH_PORT: OBJECT-библиотека — PREFIX/OUTPUT_NAME неприменимы,
# промежуточные .o собирает общая библиотека xrEngine.

