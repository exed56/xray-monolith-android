#pragma once

// XR_MONOLITH_PORT: приехал из openxray вместе с TaskManager. В monolith нет
// ни Common/Noncopyable.hpp, ни второго класса Lock — вместо них используем
// монолитовские _noncopyable.h и Lock.hpp, иначе получаем дубли объявлений.
#include "../_noncopyable.h"
#include "../Lock.hpp"

class XRCORE_API ScopeLock : xray::noncopyable
{
    Lock* syncObject;

public:
    ScopeLock(Lock* SyncObject);
    ~ScopeLock();
};
