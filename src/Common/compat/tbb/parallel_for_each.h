#pragma once

// XR_MONOLITH_PORT: tbb::parallel_for_each на std::thread.
// См. blocked_range.h — почему не oneTBB.

#include <algorithm>
#include <iterator>
#include <thread>
#include <vector>

namespace tbb
{
namespace detail
{
inline unsigned int tbb_hw_threads()
{
    const unsigned int n = std::thread::hardware_concurrency();
    return n ? n : 1u;
}
} // namespace detail

template <typename Iterator, typename Body>
void parallel_for_each(Iterator first, Iterator last, const Body& body)
{
    const size_t total = static_cast<size_t>(std::distance(first, last));
    if (total == 0)
        return;

    // Для коротких диапазонов потоки не окупаются: остаёмся на одном.
    if (total < 64)
    {
        std::for_each(first, last, body);
        return;
    }

    unsigned int threads = detail::tbb_hw_threads();
    if (threads > total)
        threads = static_cast<unsigned int>(total);
    if (threads <= 1)
    {
        std::for_each(first, last, body);
        return;
    }

    std::vector<Iterator> boundaries;
    boundaries.reserve(threads + 1);
    boundaries.push_back(first);
    const size_t step = total / threads;
    Iterator it = first;
    for (unsigned int i = 1; i < threads; ++i)
    {
        std::advance(it, static_cast<long>(step));
        boundaries.push_back(it);
    }
    boundaries.push_back(last);

    std::vector<std::thread> workers;
    workers.reserve(threads - 1);
    for (unsigned int i = 1; i < threads; ++i)
    {
        const Iterator b = boundaries[i];
        const Iterator e = boundaries[i + 1];
        workers.emplace_back([b, e, &body]() { std::for_each(b, e, body); });
    }
    std::for_each(boundaries[0], boundaries[1], body);

    for (auto& w : workers)
        w.join();
}

// Перегрузка для контейнера — в oneTBB она тоже есть, а движок зовёт
// tbb::parallel_for_each(flist, processFile), где flist это контейнер.
template <typename Container, typename Body>
void parallel_for_each(const Container& c, const Body& body)
{
    parallel_for_each(c.begin(), c.end(), body);
}

} // namespace tbb
