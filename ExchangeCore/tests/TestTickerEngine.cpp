#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "TickerEngine.h"

namespace TestTickerEngine
{
    TEST(TickerEngineTest, StartStopEngine)
    {
        TickerEngine engine;

        engine.start();

        int64_t lastPrice = engine.readState();
        EXPECT_EQ(0, lastPrice);

        engine.stop();
    }

    TEST(TickerEngineTest, PushTwoOrders)
    {
        TickerEngine engine;

        engine.start();

        Order order1{ 1, 100, 5, OrderSide::Buy, OrderType::Limit };
        Order order2{ 2, 0, 1, OrderSide::Sell, OrderType::Market };

        engine.submit(0, order1);
        engine.submit(0, order2);

        //we don't expect the matching engine to read the order, execute it and update the last traded price immidiately
        std::this_thread::sleep_for(std::chrono::microseconds(1000));

        int64_t lastPrice = engine.readState();

        EXPECT_EQ(100, lastPrice);

        engine.stop();
    }

    // Orders from two different producer slots (two rings) must both reach the matcher.
    // The sell rests in slot 0's ring, then the market buy in slot 3's ring trades against it.
    // Both are submitted before start(), so the first poll pass sees them in slot order.
    TEST(TickerEngineTest, OrdersFromTwoSlots_BothProcessed)
    {
        TickerEngine engine;

        engine.submit(0, Order{ 1, 100, 5, OrderSide::Sell, OrderType::Limit });
        engine.submit(3, Order{ 2, 0, 1, OrderSide::Buy, OrderType::Market });

        engine.start();

        std::this_thread::sleep_for(std::chrono::microseconds(1000));

        EXPECT_EQ(100, engine.readState());

        engine.stop();
    }

    // A second start() must not replace a running thread (that would call std::terminate).
    TEST(TickerEngineTest, StartTwice_Stop_NoTerminate)
    {
        TickerEngine engine;

        engine.start();
        engine.start();
        engine.stop();

        SUCCEED();
    }

    // Destroying a running engine must stop its thread instead of terminating the process.
    TEST(TickerEngineTest, DestroyWhileRunning_StopsThread)
    {
        {
            TickerEngine engine;
            engine.start();
        }

        SUCCEED();
    }
}