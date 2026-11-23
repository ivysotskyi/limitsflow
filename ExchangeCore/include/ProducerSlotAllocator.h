#pragma once

#include <atomic>
#include <cstdint>

// Gives each producer thread its own slot number, from 0 to count-1.
//
// Why: an SPSC ring must have exactly one producer thread. Each producer gets
// one slot and so one ring. Two threads must never get the same slot.
//
// Each thread calls claim() once and caches the result (thread_local in the
// caller). After that it submits to the same ring with no locking.
class ProducerSlotAllocator
{
public:
    explicit ProducerSlotAllocator(uint32_t count) noexcept
        : _count(count)
    {
    }

    // Returns true and sets slot when a free slot was claimed.
    // Returns false when all slots are already taken.
    bool claim(uint32_t& slot) noexcept
    {
        // fetch_add gives every caller a distinct number, which is what makes
        // slots unique. relaxed is enough: we don't use this counter to order
        // other memory operations.
        const uint32_t index = _next.fetch_add(1, std::memory_order_relaxed);
        if (index >= _count)
        {
            return false;
        }
        slot = index;
        return true;
    }

    // Returns the calling thread's slot. The first call claims one from the allocator;
    // later calls on the same thread return the cached value with no atomic operation.
    // Returns false only if the thread's first call finds no free slot.
    //
    // Note: the cache is per thread, not per allocator. Use one allocator per process.
    static bool currentThreadSlot(ProducerSlotAllocator& allocator, uint32_t& slot) noexcept
    {
        // thread_local: each thread has its own copy, so the cache needs no lock.
        thread_local bool hasSlot = false;
        thread_local uint32_t cachedSlot = 0;

        if (!hasSlot)
        {
            if (!allocator.claim(cachedSlot))
            {
                return false;
            }
            hasSlot = true;
        }
        slot = cachedSlot;
        return true;
    }

private:
    const uint32_t _count;
    std::atomic<uint32_t> _next{0};
};
