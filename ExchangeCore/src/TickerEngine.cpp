#include "TickerEngine.h"

#include <iostream>

TickerEngine::TickerEngine(SpscRingBuffer<Order, kOrderRingSize>& rOrderRing)
    : _rOrderRing{rOrderRing}
    , _ordersMatcher([this](const Trade& t) {onTrade(t);})
{

}

void TickerEngine::run()
{
    Order order;

    //busy loop to read the orders
    while (_running)
    {
        if (_rOrderRing.pop(order))
        {
            _ordersMatcher.submit(order);
        }
        //when we get to performance tests - no need to yield
        else
        {
            std::this_thread::yield();
        }
    }
}

void TickerEngine::onTrade(const Trade& t)
{
    _lastPrice.store(t.price, std::memory_order_release);
}