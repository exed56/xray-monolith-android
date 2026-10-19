# src/xr_3da/CMakeLists.txt
# libmain.so — точка входа для SDLActivity (см. Java getLibraries()).

add_library(main SHARED
    main.cpp
)

target_link_libraries(main
    PRIVATE
    xrEngine
    SDL2::SDL2
)

if (ANDROID)
    set_target_properties(main PROPERTIES
        PREFIX "lib"
        OUTPUT_NAME "main"
    )
endif()
