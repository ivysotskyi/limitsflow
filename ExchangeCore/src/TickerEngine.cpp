#include "TickerEngine.h"

#include <iostream>

#include <boost/core/yield_primitives.hpp>

TickerEngine::TickerEngine()
    : _ordersMatcher([this](const Trade& t) {onTrade(t);})
{

}

void TickerEngine::run()
{
    Order order;

    //busy loop to read the orders
    while (_running)
    {
        if (_orderRing.pop(order))
        {
            _ordersMatcher.submit(order);
        }
        else
        {
            boost::core::sp_thread_pause();
        }
    }
}

void TickerEngine::onTrade(const Trade& t)
{
    _lastPrice.store(t.price, std::memory_order_release);
}