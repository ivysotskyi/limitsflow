#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "TickerEngine.h"


TEST(TickerEngineTest, StartStopEngine)
{
    SpscRingBuffer<Order, kOrderRingSize> orderRing;
    TickerEngine engine(&orderRing);

    engine.start();

    double lastPrice = engine.readState();
    EXPECT_EQ(0, lastPrice);

    engine.stop();
}

TEST(TickerEngineTest, PushTwoOrders)
{
    SpscRingBuffer<Order, kOrderRingSize> orderRing;
    TickerEngine engine(&orderRing);

    engine.start();

    Order order1 { 1, 100, 5, OrderSide::Buy, OrderType::Limit };
    Order order2 { 2, 0, 1, OrderSide::Sell, OrderType::Market };

    orderRing.push(order1);
    orderRing.push(order2);

    //we don't expect the matching engine to read the order, execute it and update the last traded price immidiately
    std::this_thread::sleep_for(std::chrono::microseconds(1000));

    double lastPrice = engine.readState();

    EXPECT_EQ(100, lastPrice);

    engine.stop();
}