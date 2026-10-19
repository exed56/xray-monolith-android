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
    # dcTriListCollider.cpp уже #include-ится из dTriList.cpp (ради инлайна),
    # поэтому отдельный объект даёт дубли символов. В xrPhysics.vcxproj он
    # тоже помечен ExcludedFromBuild.
    list(FILTER XRPHYSICS_SOURCES EXCLUDE REGEX ".*dcTriListCollider\\.cpp$")
endif()

add_library(xrPhysics SHARED ${XRPHYSICS_SOURCES} ${XRPHYSICS_HEADERS})

target_include_directories(xrPhysics PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}/../Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Common
)

target_link_libraries(xrPhysics PUBLIC
    xrCore
    xrODE
    xrCDB
)

set_target_properties(xrPhysics PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "xrPhysics"
)
