#pragma once

#include <atomic>
#include <cstdint>

// Unique IDs (e.g. order IDs) to any number of threads.
class IDGenerator
{
public:
    explicit IDGenerator(uint64_t startId) noexcept
        : _next(startId)
    {
    }

    uint64_t next() noexcept
    {
        // memory_order_relaxed is enough: we only need each caller to get a distinct value.
        // We do not use this counter to order other memory operations.
        return _next.fetch_add(1, std::memory_order_relaxed);
    }

private:
    std::atomic<uint64_t> _next;
};
