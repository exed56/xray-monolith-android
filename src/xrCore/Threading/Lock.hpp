#pragma once

// XR_MONOLITH_PORT: этот заголовок приехал из openxray вместе с
// Threading/TaskManager.cpp и Threading/ScopeLock.hpp. Но в monolith уже есть
// собственный класс Lock — xrCore/Lock.hpp (объявление) + xrCore/Lock.cpp
// (реализация через LockImpl). Оба объявляют класс с именем `Lock`, поэтому
// при попадании в один TU clang даёт "redefinition of 'Lock'".
//
// Реализация одна и правильная — монолитовская, она же используется
// FS/log.cpp/Level.cpp. Поэтому просто отдаём её и отсюда.
#include "../Lock.hpp"