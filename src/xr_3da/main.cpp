// main.cpp — точка входа libmain.so.
//
// SDLActivity грузит libmain.so и ищет в нём SDL_main; вся логика старта
// движка живёт в xrEngine (x_ray.cpp, xray_main).
//
// Движок подгружается динамически, чтобы лаунчер мог выбирать его в
// зависимости от игры:
//   * libxrEngine.so     — движок Monolith (X-Ray 1.6 + правки CoC);
//                          Anomaly, GAMMA, Gunslinger (OpenXRay), CoP;
//   * libxrEngine_oxr.so — движок openxray (поддержка Чистого неба и
//                          частично Тени Чернобыля).
//
// Выбор делается по аргументу командной строки «-engine <имя>», который
// добавляет лаунчер, либо по переменной окружения XRAY_ENGINE. По умолчанию
// пробуется сначала Monolith, затем openxray.

#include <SDL.h>
#include <dlfcn.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace
{

// Имена библиотек движка в порядке перебора.
const char* const kEngineNames[] = {
    "libxrEngine.so",
    "libxrEngine_oxr.so",
};

// Достаёт значение аргумента «-engine <имя>» или переменной окружения.
std::string requested_engine(int argc, char* argv[])
{
    for (int i = 1; i < argc - 1; ++i)
    {
        if (std::strcmp(argv[i], "-engine") == 0)
        {
            return argv[i + 1];
        }
    }
    const char* env = std::getenv("XRAY_ENGINE");
    return env ? std::string(env) : std::string();
}

void* load_engine(const std::string& wanted, std::vector<void*>& opened)
{
    std::vector<std::string> order;
    if (!wanted.empty())
    {
        order.push_back("lib" + wanted + ".so");
        order.push_back("libxrEngine_" + wanted + ".so");
    }
    for (const char* name : kEngineNames)
    {
        order.push_back(name);
    }

    for (const std::string& name : order)
    {
        void* handle = dlopen(name.c_str(), RTLD_NOW | RTLD_GLOBAL);
        if (handle)
        {
            opened.push_back(handle);
            std::printf("* engine: %s\n", name.c_str());
            return handle;
        }
    }
    return nullptr;
}

} // namespace

extern "C" __attribute__((visibility("default"))) int SDL_main(int argc, char* argv[])
{
    using xray_main_t = int (*)(int, char**);

    std::vector<void*> opened;
    void* handle = load_engine(requested_engine(argc, argv), opened);
    if (!handle)
    {
        std::fprintf(stderr, "Не удалось загрузить движок (libxrEngine.so / libxrEngine_oxr.so)\n");
        return 1;
    }

    auto xray_main = reinterpret_cast<xray_main_t>(dlsym(handle, "xray_main"));
    if (!xray_main)
    {
        std::fprintf(stderr, "В движке нет точки входа xray_main\n");
        return 1;
    }

    return xray_main(argc, argv);
}
