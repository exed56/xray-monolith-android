#pragma once

// XR_MONOLITH_PORT: минимальная реализация tbb::blocked_range.
//
// В дереве лежит Intel oneTBB (src/3rd party/tbb) — но только заголовки,
// без рантайм-библиотеки, а собирать TBB под Android ради четырёх мест
// использования смысла нет. В движке от oneTBB реально зависит только
// tbb::parallel_for_each (xrSound/SoundRender_Core_SourceManager.cpp),
// остальные включения — остаточные.
//
// Этот каталог подключается ПЕРЕД src/3rd party, поэтому #include <tbb/...>
// попадает сюда, а не в oneTBB.

#include <cstddef>

namespace tbb
{
template <typename ValueType>
class blocked_range
{
public:
    blocked_range(ValueType first, ValueType last, size_t /*grainsize*/ = 1)
        : m_first(first), m_last(last) {}

    ValueType begin() const { return m_first; }
    ValueType end() const { return m_last; }
    ValueType size() const { return m_last - m_first; }
    bool empty() const { return !(m_first < m_last); }

    // Нарезка диапазона пополам — как в oneTBB, нужно для рекурсивного
    // разбиения в parallel_for.
    blocked_range split(blocked_range& r)
    {
        ValueType mid = m_first + size() / 2;
        ValueType old = m_first;
        m_first = mid;
        r.m_first = old;
        return *this;
    }

private:
    ValueType m_first;
    ValueType m_last;
};
} // namespace tbb
