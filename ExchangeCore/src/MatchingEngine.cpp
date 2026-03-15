#include "MatchingEngine.h"

#include <iostream>

MatchingEngine::MatchingEngine(SpscRingBuffer<Order, kOrderRingSize>* pOrderRing)
    : _pOrderRing{pOrderRing}
    , _ordersMatcher([this](const Trade& t) {onTrade(t);})
{

}

void MatchingEngine::run()
{
    Order order;

    //busy loop to read the orders
    while (_running)
    {
        if (_pOrderRing->pop(order))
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

void MatchingEngine::onTrade(const Trade& t)
{
    _lastPrice.store(t.price, std::memory_order_release);
}