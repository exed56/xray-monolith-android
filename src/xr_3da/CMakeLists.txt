# src/xr_3da/CMakeLists.txt
# libmain.so — точка входа для SDLActivity (см. Java getLibraries()).

add_library(main SHARED
    main.cpp
)

# XR_MONOLITH_PORT: движок подгружается динамически (dlopen) — лаунчер
# выбирает его по игре (Monolith для Anomaly/модов, openxray для CS/SoC).
# Поэтому статической связи с xrEngine нет, только ${CMAKE_DL_LIBS}.
target_link_libraries(main
    PRIVATE
    ${CMAKE_DL_LIBS}
    SDL2::SDL2
)

if (ANDROID)
    set_target_properties(main PROPERTIES
        PREFIX "lib"
        OUTPUT_NAME "main"
    )
endif()
