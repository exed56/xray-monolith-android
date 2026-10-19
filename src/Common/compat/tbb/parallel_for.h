#pragma once

// XR_MONOLITH_PORT: tbb::parallel_for на std::thread.
// См. blocked_range.h — почему не oneTBB.

#include <tbb/blocked_range.h>

#include <thread>
#include <vector>

namespace tbb
{
namespace detail
{
inline unsigned int tbb_hardware_threads()
{
    const unsigned int n = std::thread::hardware_concurrency();
    return n ? n : 1u;
}
} // namespace detail

template <typename Range, typename Body>
void parallel_for(const Range& range, const Body& body)
{
    const size_t total = range.size();
    if (total == 0)
        return;

    unsigned int threads = detail::tbb_hardware_threads();
    if (threads > total)
        threads = static_cast<unsigned int>(total);
    if (threads <= 1)
    {
        body(range);
        return;
    }

    std::vector<Range> chunks;
    chunks.reserve(threads);
    Range current = range;
    for (unsigned int i = 0; i + 1 < threads; ++i)
    {
        Range r;
        current.split(r);
        chunks.push_back(r);
    }
    chunks.push_back(current);

    std::vector<std::thread> workers;
    workers.reserve(chunks.size());
    for (size_t i = 1; i < chunks.size(); ++i)
        workers.emplace_back([&chunks, &body, i]() { body(chunks[i]); });

    body(chunks[0]);

    for (auto& w : workers)
        w.join();
}

} // namespace tbb
