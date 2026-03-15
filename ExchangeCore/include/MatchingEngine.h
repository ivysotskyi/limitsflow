#pragma once

#include <thread>

#include "SpscRingBuffer.h"
#include "Order.h"
#include "OrdersMatcher.h"

const uint32_t kOrderRingSize = 1024;

class MatchingEngine
{
public:
    //ring should be initialized externally, and used to push the orders
    MatchingEngine(SpscRingBuffer<Order, kOrderRingSize>* pOrderRing);

    void start()
    {
        _running = true;
        _thread = std::thread(&MatchingEngine::run, this);
    }

    void stop()
    {
        _running = false;
        if (_thread.joinable())
        {
            _thread.join();
        }
    }

    //not sure this API should be part of this class
    //better to read the state from different thread - so that it does not slow down MatchingEngine
    double readState() const
    {
        return _lastPrice.load(std::memory_order_acquire);
    }

private:
    void run();

    void onTrade(const Trade& t);

    //later - have ring of pointers to Orders. And pool of orders,
    //allocated statically (to avoid copying Order structure when pushing to ring)
    SpscRingBuffer<Order, kOrderRingSize>* _pOrderRing;
    OrdersMatcher _ordersMatcher;

    std::atomic<double> _lastPrice;

    std::thread _thread;
    std::atomic<bool> _running {false};

};