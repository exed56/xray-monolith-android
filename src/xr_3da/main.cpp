// main.cpp — тонкая точка входа libmain.so (аналог openxray xr_3da/entry_point.cpp).
// SDLActivity грузит libmain.so и ищет в нём SDL_main; вся логика старта движка
// живёт в xrEngine (x_ray.cpp, xray_main) — здесь только прокидка.

#include <SDL.h>

extern "C"
{
    int xray_main(int argc, char* argv[]);
}

extern "C" __attribute__((visibility("default"))) int SDL_main(int argc, char* argv[])
{
    return xray_main(argc, argv);
}
