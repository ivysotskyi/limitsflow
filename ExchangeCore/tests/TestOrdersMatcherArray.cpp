#include <gtest/gtest.h>
#include <gtest/gtest-typed-test.h>
#include <vector>

#include "Order.h"
#include "OrdersMatcher.h"
#include "OrdersMatcherArray.h"

namespace TestOrdersMatcherArray
{

    template <typename TOrdersMatcher>
    class OrdersMatcherArrayTestsFixture : public ::testing::Test
    {
    protected:
        OrdersMatcherArrayTestsFixture()
            : matcher([&](const Trade& trade) {
                this->trades.push_back(trade);
                })
        {
        }
        std::vector<Trade> trades;
        TOrdersMatcher matcher;
    };

    using SmallPoolOrdersMatcherArrayFixture = OrdersMatcherArrayTestsFixture<OrdersMatcherArrayTemplate<10, 4>>;

    using OrdersMatcherImplementations = ::testing::Types<
        OrdersMatcher,
        OrdersMatcherArrayTemplate<100000>
    >;

    TEST_F(SmallPoolOrdersMatcherArrayFixture, PoolExhaustionDoesNotCrashAndDropsOrders)
    {
        // allocate pool fully by submitting 4 limit buy orders
        matcher.submit(Order{ 1, 1, 1, OrderSide::Buy, OrderType::Limit });
        matcher.submit(Order{ 2, 2, 1, OrderSide::Buy, OrderType::Limit });
        matcher.submit(Order{ 3, 3, 1, OrderSide::Buy, OrderType::Limit });
        matcher.submit(Order{ 4, 4, 1, OrderSide::Buy, OrderType::Limit });

        // this one should fail to enqueue because the pool is exhausted
        matcher.submit(Order{ 5, 5, 1, OrderSide::Buy, OrderType::Limit });

        // market sell consumes available 4 buys
        matcher.submit(Order{ 100, 0, 5, OrderSide::Sell, OrderType::Market });

        // expect exactly 4 trades (the 5th buy was dropped)
        ASSERT_EQ(trades.size(), 4u);
    }

    TYPED_TEST_SUITE(OrdersMatcherArrayTestsFixture, OrdersMatcherImplementations);

    TYPED_TEST(OrdersMatcherArrayTestsFixture, LimitBuyMatchesExistingAsk)
    {
        this->matcher.submit(Order{ 1, 5, 10, OrderSide::Sell, OrderType::Limit });
        this->matcher.submit(Order{ 2, 5, 6, OrderSide::Buy, OrderType::Limit });

        ASSERT_EQ(this->trades.size(), 1u);
        EXPECT_EQ(this->trades[0].makerId, 1u);
        EXPECT_EQ(this->trades[0].takerId, 2u);
        EXPECT_EQ(this->trades[0].traded, 6);
        EXPECT_EQ(this->trades[0].price, 5);
    }

    TYPED_TEST(OrdersMatcherArrayTestsFixture, MarketSellMatchesBestBidFirst)
    {
        this->matcher.submit(Order{ 1, 4000, 5, OrderSide::Buy, OrderType::Limit });
        this->matcher.submit(Order{ 2, 5000, 8, OrderSide::Buy, OrderType::Limit });
        this->matcher.submit(Order{ 3, 0, 10, OrderSide::Sell, OrderType::Market });

        ASSERT_EQ(this->trades.size(), 2u);
        EXPECT_EQ(this->trades[0].makerId, 2u);
        EXPECT_EQ(this->trades[0].takerId, 3u);
        EXPECT_EQ(this->trades[0].traded, 8);
        EXPECT_EQ(this->trades[0].price, 5000);

        EXPECT_EQ(this->trades[1].makerId, 1u);
        EXPECT_EQ(this->trades[1].takerId, 3u);
        EXPECT_EQ(this->trades[1].traded, 2);
        EXPECT_EQ(this->trades[1].price, 4000);
    }

    TYPED_TEST(OrdersMatcherArrayTestsFixture, SamePriceQueueMaintainsFifo)
    {
        this->matcher.submit(Order{ 1, 5, 3, OrderSide::Sell, OrderType::Limit });
        this->matcher.submit(Order{ 2, 5, 4, OrderSide::Sell, OrderType::Limit });
        this->matcher.submit(Order{ 3, 0, 6, OrderSide::Buy, OrderType::Market });

        ASSERT_EQ(this->trades.size(), 2u);
        EXPECT_EQ(this->trades[0].makerId, 1u);
        EXPECT_EQ(this->trades[0].traded, 3);
        EXPECT_EQ(this->trades[1].makerId, 2u);
        EXPECT_EQ(this->trades[1].traded, 3);
    }

    TYPED_TEST(OrdersMatcherArrayTestsFixture, LimitSellMatchesExistingBid)
    {
        this->matcher.submit(Order{ 1, 5, 7, OrderSide::Buy, OrderType::Limit });
        this->matcher.submit(Order{ 2, 5, 4, OrderSide::Sell, OrderType::Limit });

        ASSERT_EQ(this->trades.size(), 1u);
        EXPECT_EQ(this->trades[0].makerId, 1u);
        EXPECT_EQ(this->trades[0].takerId, 2u);
        EXPECT_EQ(this->trades[0].traded, 4);
        EXPECT_EQ(this->trades[0].price, 5);
    }

    TYPED_TEST(OrdersMatcherArrayTestsFixture, MarketBuyMatchesBestAskFirst)
    {
        this->matcher.submit(Order{ 1, 4, 2, OrderSide::Sell, OrderType::Limit });
        this->matcher.submit(Order{ 2, 6, 3, OrderSide::Sell, OrderType::Limit });
        this->matcher.submit(Order{ 3, 0, 4, OrderSide::Buy, OrderType::Market });

        ASSERT_EQ(this->trades.size(), 2u);
        EXPECT_EQ(this->trades[0].makerId, 1u);
        EXPECT_EQ(this->trades[0].takerId, 3u);
        EXPECT_EQ(this->trades[0].traded, 2);
        EXPECT_EQ(this->trades[0].price, 4);

        EXPECT_EQ(this->trades[1].makerId, 2u);
        EXPECT_EQ(this->trades[1].takerId, 3u);
        EXPECT_EQ(this->trades[1].traded, 2);
        EXPECT_EQ(this->trades[1].price, 6);
    }

    TYPED_TEST(OrdersMatcherArrayTestsFixture, LimitBuyQueuesUntilMatchingSellArrives)
    {
        this->matcher.submit(Order{ 1, 5, 10, OrderSide::Buy, OrderType::Limit });
        this->matcher.submit(Order{ 2, 6, 3, OrderSide::Sell, OrderType::Limit });
        this->matcher.submit(Order{ 3, 5, 3, OrderSide::Sell, OrderType::Limit });

        ASSERT_EQ(this->trades.size(), 1u);
        EXPECT_EQ(this->trades[0].makerId, 1u);
        EXPECT_EQ(this->trades[0].takerId, 3u);
        EXPECT_EQ(this->trades[0].traded, 3);
        EXPECT_EQ(this->trades[0].price, 5);
    }

    TYPED_TEST(OrdersMatcherArrayTestsFixture, PartialFillUsesLowerPriceAfterBestBidExhausted)
    {
        this->matcher.submit(Order{ 1, 5, 5, OrderSide::Buy, OrderType::Limit });
        this->matcher.submit(Order{ 2, 6, 5, OrderSide::Buy, OrderType::Limit });
        this->matcher.submit(Order{ 3, 6, 7, OrderSide::Sell, OrderType::Limit });
        // Only the top bid (price 6) is matched against the sell limit 6.
        ASSERT_EQ(this->trades.size(), 1u);
        EXPECT_EQ(this->trades[0].makerId, 2u);
        EXPECT_EQ(this->trades[0].takerId, 3u);
        EXPECT_EQ(this->trades[0].traded, 5);
        EXPECT_EQ(this->trades[0].price, 6);

        // Remaining quantity (2) should be queued at the sell's limit price (6).
        // Submit a buy at price 6 to consume the queued remaining amount.
        this->matcher.submit(Order{ 4, 6, 2, OrderSide::Buy, OrderType::Limit });
        ASSERT_EQ(this->trades.size(), 2u);
        EXPECT_EQ(this->trades[1].makerId, 3u);
        EXPECT_EQ(this->trades[1].takerId, 4u);
        EXPECT_EQ(this->trades[1].traded, 2);
        EXPECT_EQ(this->trades[1].price, 6);
    }

    TYPED_TEST(OrdersMatcherArrayTestsFixture, LimitBuyDoesNotCrossWhenPriceTooLow)
    {
        // existing ask at price 5
        this->matcher.submit(Order{ 1, 5, 5, OrderSide::Sell, OrderType::Limit });
        // buy limit at lower price 4 should NOT cross
        this->matcher.submit(Order{ 2, 4, 3, OrderSide::Buy, OrderType::Limit });

        ASSERT_EQ(this->trades.size(), 0u);

        // now a sell at price 4 arrives and should match the queued buy
        this->matcher.submit(Order{ 3, 4, 2, OrderSide::Sell, OrderType::Limit });
        ASSERT_EQ(this->trades.size(), 1u);
        EXPECT_EQ(this->trades[0].makerId, 2u);
        EXPECT_EQ(this->trades[0].takerId, 3u);
        EXPECT_EQ(this->trades[0].traded, 2);
        EXPECT_EQ(this->trades[0].price, 4);
    }

    TYPED_TEST(OrdersMatcherArrayTestsFixture, MarketBuyPartiallyFillsAcrossLevels)
    {
        // asks at two price levels
        this->matcher.submit(Order{ 1, 4, 2, OrderSide::Sell, OrderType::Limit });
        this->matcher.submit(Order{ 2, 5, 3, OrderSide::Sell, OrderType::Limit });

        // market buy that requires consuming both levels
        this->matcher.submit(Order{ 3, 0, 4, OrderSide::Buy, OrderType::Market });

        ASSERT_EQ(this->trades.size(), 2u);
        EXPECT_EQ(this->trades[0].makerId, 1u);
        EXPECT_EQ(this->trades[0].takerId, 3u);
        EXPECT_EQ(this->trades[0].traded, 2);
        EXPECT_EQ(this->trades[0].price, 4);

        EXPECT_EQ(this->trades[1].makerId, 2u);
        EXPECT_EQ(this->trades[1].takerId, 3u);
        EXPECT_EQ(this->trades[1].traded, 2);
        EXPECT_EQ(this->trades[1].price, 5);
    }

    TYPED_TEST(OrdersMatcherArrayTestsFixture, LimitSellLeavesMakerRemaining)
    {
        // buy maker with quantity 5
        this->matcher.submit(Order{ 1, 6, 5, OrderSide::Buy, OrderType::Limit });
        // sell taker that partially fills the buy (trader 1 remains with qty 2)
        this->matcher.submit(Order{ 2, 6, 3, OrderSide::Sell, OrderType::Limit });

        ASSERT_EQ(this->trades.size(), 1u);
        EXPECT_EQ(this->trades[0].makerId, 1u);
        EXPECT_EQ(this->trades[0].takerId, 2u);
        EXPECT_EQ(this->trades[0].traded, 3);
        EXPECT_EQ(this->trades[0].price, 6);

        // another sell at same price should consume remaining 2 from maker 1
        this->matcher.submit(Order{ 3, 6, 2, OrderSide::Sell, OrderType::Limit });
        ASSERT_EQ(this->trades.size(), 2u);
        EXPECT_EQ(this->trades[1].makerId, 1u);
        EXPECT_EQ(this->trades[1].takerId, 3u);
        EXPECT_EQ(this->trades[1].traded, 2);
        EXPECT_EQ(this->trades[1].price, 6);
    }

    TYPED_TEST(OrdersMatcherArrayTestsFixture, MarketBuyOnEmptyBookDoesNothing)
    {
        // no asks in book; market buy should produce no trades
        this->matcher.submit(Order{ 1, 0, 5, OrderSide::Buy, OrderType::Market });
        ASSERT_EQ(this->trades.size(), 0u);
    }
}