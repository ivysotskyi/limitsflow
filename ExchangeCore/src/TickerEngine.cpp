#include "TickerEngine.h"

#include <chrono>
#include <iostream>

#include <boost/core/yield_primitives.hpp>

namespace
{
    // how many empty ring checks (with a CPU pause between them) before the engine starts sleeping
    // one pause is ~10-140 CPU cycles depending on CPU, so this is roughly 3-50 microseconds of spinning
    constexpr uint32_t kMaxIdleSpins = 1000;

    // sleep between ring checks once the engine is idle
    // NOTE: on Windows the real sleep is usually 1 ms or more, regardless of this value
    constexpr auto kIdleSleep = std::chrono::microseconds(50);
}

TickerEngine::TickerEngine()
    : _ordersMatcher([this](const Trade& t) {onTrade(t);})
{

}

void TickerEngine::run()
{
    Order order;
    uint32_t idleSpins = 0;

    //busy loop to read the orders; sleeps only after the ring has been empty for a while
    while (_running)
    {
        if (_orderRing.pop(order))
        {
            _ordersMatcher.submit(order);
            idleSpins = 0;
        }
        else if (idleSpins < kMaxIdleSpins)
        {
            //short gap between orders - keep spinning, no OS call
            ++idleSpins;
            boost::core::sp_thread_pause();
        }
        else
        {
            //idle - give the CPU core back to the OS
            std::this_thread::sleep_for(kIdleSleep);
        }
    }
}

void TickerEngine::onTrade(const Trade& t)
{
    _lastPrice.store(t.price, std::memory_order_release);
}