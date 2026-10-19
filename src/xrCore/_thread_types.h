#pragma once

// XR_MONOLITH_PORT: PPL (parallel patterns library) — MSVC-only; на POSIX
// последовательные эквиваленты (атумики из std::atomic остаются).
#include <atomic>
#include <algorithm>
#include <vector>
#include <unordered_map>

// Atomic types
using xr_atomic_u32 = std::atomic_uint32_t;
using xr_atomic_s32 = std::atomic_int;
using xr_atomic_bool = std::atomic_bool;

// Tasks Redefinition (POSIX: последовательный запуск)
class xr_task_group
{
public:
	template <class F>
	void run(F f) { f(); }
	void wait() {}
};

template <typename T, typename U, class Hash = std::hash<T>, class Pred = std::equal_to<T>>
using xr_concurrent_unordered_map = std::unordered_map<T, U, Hash, Pred>;

template <typename T, typename allocator = std::allocator<T>>
using xr_concurrent_vector = std::vector<T, allocator>;

template<typename BlockRangeType, typename Body>
inline void xr_parallel_for(BlockRangeType Begin, BlockRangeType End, Body Functor)
{
	for (BlockRangeType i = Begin; i != End; ++i)
		Functor(i);
}

template<typename Index, typename Body>
inline void xr_parallel_foreach(Index Begin, Index End, Body Functor)
{
	for (Index i = Begin; i != End; ++i)
		Functor(i);
}

// POSIX: сортировки из std
template<typename Data, typename Body>
inline void xr_parallel_sort(Data& data, Body functor)
{
	std::sort(std::begin(data), std::end(data), functor);
}

template<typename Data, typename Body>
inline void xr_sort(Data& data, Body functor)
{
	std::sort(std::begin(data), std::end(data), functor);
}

template<typename Data, typename Body>
inline void xr_stable_sort(Data& data, Body functor)
{
	std::stable_sort(std::begin(data), std::end(data), functor);
}
