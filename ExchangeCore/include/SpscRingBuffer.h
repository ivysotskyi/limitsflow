#pragma once

#include <atomic>

template <typename T, uint32_t Capacity>
class SpscRingBuffer
{
public:
    bool push(const T& item) noexcept
    {
        auto head = _head.load(std::memory_order_relaxed);
        auto next = increment(head);

        if (next == _tail.load(std::memory_order_acquire))
            return false; //full

        _buffer[head] = item;
        _head.store(next, std::memory_order_release);
        return true;
    }

    bool pop(T& item) noexcept
    {
        auto tail = _tail.load(std::memory_order_relaxed);

        if (tail == _head.load(std::memory_order_acquire))
            return false; //empty

        item = _buffer[tail];
        _tail.store(increment(_tail), std::memory_order_release);
        return true;
    }

private:
    uint32_t increment(uint32_t index) const noexcept
    {
        return (index + 1) % Capacity;
    }

    alignas(std::hardware_destructive_interference_size) std::atomic<uint32_t> _head;
    alignas(std::hardware_destructive_interference_size) std::atomic<uint32_t> _tail;

    T _buffer[Capacity];

};