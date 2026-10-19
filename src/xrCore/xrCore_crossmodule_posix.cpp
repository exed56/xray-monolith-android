// XR_MONOLITH_PORT: межмодульные символы xrCore -> xrEngine.
//
// NDK r27 линкует shared-библиотеки с -Wl,--no-undefined, поэтому
// неопределённый символ в libxrCore.so — это ошибка линковки, а не
// «разрешится потом». На Windows тот же код работал за счёт экспорта из
// xrEngine.dll.
//
// Пять символов нужны xrCore только для баннера при старте:
//
//   build_date, build_id                 -> xrEngine/x_ray.cpp
//   get_modded_exes_name                 -> xrServerEntities
//   get_modded_exes_version_string       -> xrServerEntities
//   is_console_mark                      -> xrEngine/XR_IOConsole.cpp
//
// Объявляем их weak: линкер перестаёт требовать определения, а подстановка
// происходит в момент загрузки из глобальной таблицы символов. Если
// соответствующая библиотека не загружена, символ будет null — поэтому
// единственное место их использования (xrCore.cpp, печать версии) проверяет
// указатель и печатает прочерк.

#include "stdafx.h"
#pragma hdrstop

#if defined(XR_PLATFORM_POSIX)

extern "C++" {
}

#define XR_WEAK_FROM_ENGINE __attribute__((weak))

XR_WEAK_FROM_ENGINE LPCSTR build_date = nullptr;
XR_WEAK_FROM_ENGINE u32 build_id = 0;

XR_WEAK_FROM_ENGINE LPCSTR get_modded_exes_name() { return nullptr; }
XR_WEAK_FROM_ENGINE xr_string get_modded_exes_version_string() { return xr_string(); }
XR_WEAK_FROM_ENGINE bool is_console_mark(int) { return false; }

#endif // XR_PLATFORM_POSIX