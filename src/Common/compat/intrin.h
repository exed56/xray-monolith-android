#pragma once

// XR_MONOLITH_PORT: заглушка MSVC <intrin.h>.
//
// xr_object.cpp включает его ради одного intrinsic'а —
// _InterlockedCompareExchange. На Android это обычная атомарная операция,
// доступная как __atomic_* в самом компиляторе. Объявляем функцию вручную
// поверх атомарной примитивы, чтобы код движка не менялся.
#if defined(__GNUC__) || defined(__clang__)
static inline long _InterlockedCompareExchange(volatile long* Destination, long Exchange, long Comparand)
{
    return __sync_val_compare_and_swap(Destination, Exchange, Comparand);
}
#endif
