#pragma once

#include <atomic>
#include <new>

namespace appconfig
{
#ifdef __cpp_lib_hardware_interference_size
    using std::hardware_destructive_interference_size;
#else
    // 64 bytes is the standard cache line size for most modern CPUs
    // Change to 128 if targeting Apple Silicon exclusively
    constexpr std::size_t hardware_destructive_interference_size = 128;
#endif
}

template <typename T, uint32_t Capacity>
class SpscRingBuffer
{
public:
    static_assert(Capacity > 0 && (Capacity & (Capacity - 1)) == 0, 
                  "Capacity must be a power of two for high-performance bitwise wrapping.");
    
    static_assert(std::is_copy_constructible_v<T> || std::is_move_constructible_v<T>,
                  "Type must be copy or move constructible.");


    bool push(const T& item) noexcept
    {
        // Read the current write-position into a local CPU register
        // Relaxed is safe because ONLY the producer thread modifies '_head' - it cannot be stale here
        auto head = _head.load(std::memory_order_relaxed);

        // Calculate the next theoretical slot position using high-performance bitwise wrapping math
        auto next = increment(head);

        // (ACQUIRE BARRIER): Read where the consumer thread currently is to check if the queue is full
        // ACQUIRE guarantees that NO subsequent lines (like the non-atomic write below) can be reordered EARLIER than this check
        // It also forces a hardware handshake, ensuring we see that the consumer has completely stepped away from the slot
        if (next == _tail.load(std::memory_order_acquire))
            return false; //full

        // Write the data into the array. This is a normal, non-atomic, highly optimized memory operation
        // The ACQUIRE barrier above guarantees this line cannot execute until the 'full' check passes
        _buffer[head] = item;

        // (RELEASE BARRIER): Update the write-pointer to expose the new item to the consumer thread
        // RELEASE acts as a one-way timeline wall; it forces the compiler and CPU to finish copying the data into 
        // '_buffer[head]' ABOVE before publishing the new '_head' index value to the rest of the CPU cores
        _head.store(next, std::memory_order_release);
        return true;
    }

    bool pop(T& item) noexcept
    {
        // Read the current read-position into a local CPU register
        // Relaxed is safe because ONLY the consumer thread modifies '_tail'; it cannot be stale here
        auto tail = _tail.load(std::memory_order_relaxed);

        // (ACQUIRE BARRIER): Read where the producer thread currently is to check if the queue is empty
        // ACQUIRE pairs with the producer's RELEASE to ensure we see the most recent data written into the buffer slot
        // It forms a strict timeline wall: the CPU is legally forbidden from pre-fetching or reading from '_buffer[tail]' 
        // until this check successfully proves that new data is actually present
        if (tail == _head.load(std::memory_order_acquire))
            return false; //empty

        // Copy/move the item out of the buffer slot into the user's variable. Normal non-atomic memory read/write
        // The ACQUIRE barrier above guarantees this line cannot read a slot until the producer has finished writing it
        item = _buffer[tail];

        // (RELEASE BARRIER): Advance the read-pointer to signal to the producer that this slot is now free
        // RELEASE creates a timeline wall; it guarantees that the data copying step ABOVE is 100% finished before the 
        // producer thread is notified that it is allowed to swoop in and overwrite '_buffer[tail]'
        // FIX NOTE: Using the local variable 'tail' inside increment() keeps this fast and avoids a redundant atomic load
        _tail.store(increment(_tail), std::memory_order_release);
        return true;
    }

private:
    uint32_t increment(uint32_t index) const noexcept
    {
        //fast bitwise wrapping for power-of-two capacity. Instead of slow modulo division.
        return (index + 1) & (Capacity - 1);
    }

    alignas(appconfig::hardware_destructive_interference_size) std::atomic<uint32_t> _head;
    alignas(appconfig::hardware_destructive_interference_size) std::atomic<uint32_t> _tail;


    T _buffer[Capacity];

};
