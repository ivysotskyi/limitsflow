#pragma once

#include <array>
#include <cassert>
#include <thread>

#include "SpscRingBuffer.h"
#include "Order.h"
#include "OrdersMatcher.h"

namespace appconfig
{
    const uint32_t kOrderRingSize = 1024;

    // one ring per producer slot (see ProducerSlotAllocator); each ring has exactly one producer thread
    const uint32_t kProducerSlots = 8;
}

// responsibilities of this class:
// run a separate thead with a matcher (for a separate ticker, initialized externally)
// accept orders from ring buffer and execute with matcher
// provide API to read the state of order book
class TickerEngine
{
public:
    TickerEngine();

    // A std::thread that is still joinable cannot be assigned to again:
    // doing so calls std::terminate. So a second start() must do nothing.
    void start()
    {
        if (_thread.joinable())
        {
            return;
        }
        _running = true;
        _thread = std::thread(&TickerEngine::run, this);
    }

    void stop()
    {
        _running = false;
        if (_thread.joinable())
        {
            _thread.join();
        }
    }

    // Destroying a running engine must stop its thread first. Otherwise the joinable
    // std::thread would call std::terminate when it is destroyed.
    ~TickerEngine()
    {
        stop();
    }

    // slot must be the caller's own slot: only one thread may submit through a given slot
    bool submit(uint32_t slot, const Order& order)
    {
        return _orderRings[slot].push(order);
    }

    //not sure this API should be part of this class
    //better to read the state from different thread - so that it does not slow down MatchingEngine
    int64_t readState() const
    {
        return _lastPrice.load(std::memory_order_acquire);
    }

private:
    void run();

    void onTrade(const Trade& t);

    //later - have ring of pointers to Orders. And pool of orders,
    //allocated statically (to avoid copying Order structure when pushing to ring)
    alignas(std::hardware_destructive_interference_size) std::array<SpscRingBuffer<Order, appconfig::kOrderRingSize>, appconfig::kProducerSlots> _orderRings;
    alignas(std::hardware_destructive_interference_size) OrdersMatcher _ordersMatcher;

    //next steps here to optimize reading state by other threads:
    //sequence lock
    //double buffer pointer flip
    //tripple buffer
    //these would require performance unit test and measurements
    alignas(std::hardware_destructive_interference_size) std::atomic<int64_t> _lastPrice;

    std::thread _thread;
    std::atomic<bool> _running {false};

};
