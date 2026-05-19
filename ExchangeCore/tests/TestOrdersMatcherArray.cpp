#include <gtest/gtest.h>
#include <vector>

#include "Order.h"
#include "OrdersMatcherArray.h"

TEST(OrdersMatcherArrayTests, LimitBuyMatchesExistingAsk)
{
    std::vector<Trade> trades;
    OrdersMatcherArray<10> matcher([&](const Trade& trade) {
        trades.push_back(trade);
    });

    matcher.submit(Order{1, 5, 10, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{2, 5, 6, OrderSide::Buy, OrderType::Limit, nullptr, nullptr,});

    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].makerId, 1u);
    EXPECT_EQ(trades[0].takerId, 2u);
    EXPECT_EQ(trades[0].traded, 6);
    EXPECT_EQ(trades[0].price, 5);
}

TEST(OrdersMatcherArrayTests, MarketSellMatchesBestBidFirst)
{
    std::vector<Trade> trades;
    OrdersMatcherArray<10> matcher([&](const Trade& trade) {
        trades.push_back(trade);
    });

    matcher.submit(Order{1, 4, 5, OrderSide::Buy, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{2, 5, 8, OrderSide::Buy, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{3, 0, 10, OrderSide::Sell, OrderType::Market, nullptr, nullptr,});

    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0].makerId, 2u);
    EXPECT_EQ(trades[0].takerId, 3u);
    EXPECT_EQ(trades[0].traded, 8);
    EXPECT_EQ(trades[0].price, 5);

    EXPECT_EQ(trades[1].makerId, 1u);
    EXPECT_EQ(trades[1].takerId, 3u);
    EXPECT_EQ(trades[1].traded, 2);
    EXPECT_EQ(trades[1].price, 4);
}

TEST(OrdersMatcherArrayTests, SamePriceQueueMaintainsFifo)
{
    std::vector<Trade> trades;
    OrdersMatcherArray<10> matcher([&](const Trade& trade) {
        trades.push_back(trade);
    });

    matcher.submit(Order{1, 5, 3, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{2, 5, 4, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{3, 0, 6, OrderSide::Buy, OrderType::Market, nullptr, nullptr,});

    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0].makerId, 1u);
    EXPECT_EQ(trades[0].traded, 3);
    EXPECT_EQ(trades[1].makerId, 2u);
    EXPECT_EQ(trades[1].traded, 3);
}

TEST(OrdersMatcherArrayTests, LimitSellMatchesExistingBid)
{
    std::vector<Trade> trades;
    OrdersMatcherArray<10> matcher([&](const Trade& trade) {
        trades.push_back(trade);
    });

    matcher.submit(Order{1, 5, 7, OrderSide::Buy, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{2, 5, 4, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});

    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].makerId, 1u);
    EXPECT_EQ(trades[0].takerId, 2u);
    EXPECT_EQ(trades[0].traded, 4);
    EXPECT_EQ(trades[0].price, 5);
}

TEST(OrdersMatcherArrayTests, MarketBuyMatchesBestAskFirst)
{
    std::vector<Trade> trades;
    OrdersMatcherArray<10> matcher([&](const Trade& trade) {
        trades.push_back(trade);
    });

    matcher.submit(Order{1, 4, 2, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{2, 6, 3, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{3, 0, 4, OrderSide::Buy, OrderType::Market, nullptr, nullptr,});

    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0].makerId, 1u);
    EXPECT_EQ(trades[0].takerId, 3u);
    EXPECT_EQ(trades[0].traded, 2);
    EXPECT_EQ(trades[0].price, 4);

    EXPECT_EQ(trades[1].makerId, 2u);
    EXPECT_EQ(trades[1].takerId, 3u);
    EXPECT_EQ(trades[1].traded, 2);
    EXPECT_EQ(trades[1].price, 6);
}

TEST(OrdersMatcherArrayTests, LimitBuyQueuesUntilMatchingSellArrives)
{
    std::vector<Trade> trades;
    OrdersMatcherArray<10> matcher([&](const Trade& trade) {
        trades.push_back(trade);
    });

    matcher.submit(Order{1, 5, 10, OrderSide::Buy, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{2, 6, 3, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{3, 5, 3, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});

    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].makerId, 1u);
    EXPECT_EQ(trades[0].takerId, 3u);
    EXPECT_EQ(trades[0].traded, 3);
    EXPECT_EQ(trades[0].price, 5);
}

TEST(OrdersMatcherArrayTests, PartialFillUsesLowerPriceAfterBestBidExhausted)
{
    std::vector<Trade> trades;
    OrdersMatcherArray<10> matcher([&](const Trade& trade) {
        trades.push_back(trade);
    });

    matcher.submit(Order{1, 5, 5, OrderSide::Buy, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{2, 6, 5, OrderSide::Buy, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{3, 6, 7, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});
    // Only the top bid (price 6) is matched against the sell limit 6.
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].makerId, 2u);
    EXPECT_EQ(trades[0].takerId, 3u);
    EXPECT_EQ(trades[0].traded, 5);
    EXPECT_EQ(trades[0].price, 6);

    // Remaining quantity (2) should be queued at the sell's limit price (6).
    // Submit a buy at price 6 to consume the queued remaining amount.
    matcher.submit(Order{4, 6, 2, OrderSide::Buy, OrderType::Limit, nullptr, nullptr,});
    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[1].makerId, 3u);
    EXPECT_EQ(trades[1].takerId, 4u);
    EXPECT_EQ(trades[1].traded, 2);
    EXPECT_EQ(trades[1].price, 6);
}

TEST(OrdersMatcherArrayTests, LimitBuyDoesNotCrossWhenPriceTooLow)
{
    std::vector<Trade> trades;
    OrdersMatcherArray<10> matcher([&](const Trade& trade) { trades.push_back(trade); });

    // existing ask at price 5
    matcher.submit(Order{1, 5, 5, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});
    // buy limit at lower price 4 should NOT cross
    matcher.submit(Order{2, 4, 3, OrderSide::Buy, OrderType::Limit, nullptr, nullptr,});

    ASSERT_EQ(trades.size(), 0u);

    // now a sell at price 4 arrives and should match the queued buy
    matcher.submit(Order{3, 4, 2, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});
    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].makerId, 2u);
    EXPECT_EQ(trades[0].takerId, 3u);
    EXPECT_EQ(trades[0].traded, 2);
    EXPECT_EQ(trades[0].price, 4);
}

TEST(OrdersMatcherArrayTests, MarketBuyPartiallyFillsAcrossLevels)
{
    std::vector<Trade> trades;
    OrdersMatcherArray<10> matcher([&](const Trade& trade) { trades.push_back(trade); });

    // asks at two price levels
    matcher.submit(Order{1, 4, 2, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});
    matcher.submit(Order{2, 5, 3, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});

    // market buy that requires consuming both levels
    matcher.submit(Order{3, 0, 4, OrderSide::Buy, OrderType::Market, nullptr, nullptr,});

    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0].makerId, 1u);
    EXPECT_EQ(trades[0].takerId, 3u);
    EXPECT_EQ(trades[0].traded, 2);
    EXPECT_EQ(trades[0].price, 4);

    EXPECT_EQ(trades[1].makerId, 2u);
    EXPECT_EQ(trades[1].takerId, 3u);
    EXPECT_EQ(trades[1].traded, 2);
    EXPECT_EQ(trades[1].price, 5);
}

TEST(OrdersMatcherArrayTests, LimitSellLeavesMakerRemaining)
{
    std::vector<Trade> trades;
    OrdersMatcherArray<10> matcher([&](const Trade& trade) { trades.push_back(trade); });

    // buy maker with quantity 5
    matcher.submit(Order{1, 6, 5, OrderSide::Buy, OrderType::Limit, nullptr, nullptr,});
    // sell taker that partially fills the buy (trader 1 remains with qty 2)
    matcher.submit(Order{2, 6, 3, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});

    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].makerId, 1u);
    EXPECT_EQ(trades[0].takerId, 2u);
    EXPECT_EQ(trades[0].traded, 3);
    EXPECT_EQ(trades[0].price, 6);

    // another sell at same price should consume remaining 2 from maker 1
    matcher.submit(Order{3, 6, 2, OrderSide::Sell, OrderType::Limit, nullptr, nullptr,});
    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[1].makerId, 1u);
    EXPECT_EQ(trades[1].takerId, 3u);
    EXPECT_EQ(trades[1].traded, 2);
    EXPECT_EQ(trades[1].price, 6);
}

TEST(OrdersMatcherArrayTests, MarketBuyOnEmptyBookDoesNothing)
{
    std::vector<Trade> trades;
    OrdersMatcherArray<10> matcher([&](const Trade& trade) { trades.push_back(trade); });

    // no asks in book; market buy should produce no trades
    matcher.submit(Order{1, 0, 5, OrderSide::Buy, OrderType::Market, nullptr, nullptr});
    ASSERT_EQ(trades.size(), 0u);
}

TEST(OrdersMatcherArrayTests, PoolExhaustionDoesNotCrashAndDropsOrders)
{
    std::vector<Trade> trades;
    // small pool size to force exhaustion
    OrdersMatcherArray<10, 4> matcher([&](const Trade& trade) { trades.push_back(trade); });

    // allocate pool fully by submitting 4 limit buy orders
    matcher.submit(Order{1, 1, 1, OrderSide::Buy, OrderType::Limit, nullptr, nullptr});
    matcher.submit(Order{2, 2, 1, OrderSide::Buy, OrderType::Limit, nullptr, nullptr});
    matcher.submit(Order{3, 3, 1, OrderSide::Buy, OrderType::Limit, nullptr, nullptr});
    matcher.submit(Order{4, 4, 1, OrderSide::Buy, OrderType::Limit, nullptr, nullptr});

    // this one should fail to enqueue because the pool is exhausted
    matcher.submit(Order{5, 5, 1, OrderSide::Buy, OrderType::Limit, nullptr, nullptr});

    // market sell consumes available 4 buys
    matcher.submit(Order{100, 0, 5, OrderSide::Sell, OrderType::Market, nullptr, nullptr});

    // expect exactly 4 trades (the 5th buy was dropped)
    ASSERT_EQ(trades.size(), 4u);
}