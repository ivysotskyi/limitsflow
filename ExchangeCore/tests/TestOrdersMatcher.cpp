#include <gtest/gtest.h>
#include <gtest/gtest-typed-test.h>
#include <gmock/gmock.h>

#include "OrdersMatcher.h"
#include "OrdersMatcherArray.h"

namespace TestOrdersMatcher
{

    using ::testing::StrictMock;
    using ::testing::InSequence;

    class MockTradeHandler
    {
    public:
        MOCK_METHOD(void, handleTrade, (const Trade& trade), ());
    };

    template <typename TOrdersMatcher>
    class OrdersMatcherTestsFixture : public ::testing::Test
    {
    protected:
        OrdersMatcherTestsFixture()
            : matcher([this](const Trade& trade) { handler.handleTrade(trade); })
        {
        }

    protected:
        StrictMock<MockTradeHandler> handler;
        TOrdersMatcher matcher;

    };

    using OrdersMatcherImplementations = ::testing::Types<
        OrdersMatcher,
        OrdersMatcherArrayTemplate<100000>
    >;

    TYPED_TEST_SUITE(OrdersMatcherTestsFixture, OrdersMatcherImplementations);

    TYPED_TEST(OrdersMatcherTestsFixture, ManyLimitBuyOrders_OneMarketSellOrderCoversSeveralLimits_CheckTradesSequence)
    {
		InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(this->handler, handleTrade(Trade{ 3, 5, 10, 1013 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 4, 5, 15, 1013 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 2, 5, 8, 1012 })).Times(1);
        
        this->matcher.submit(Order{ 1,1011,5,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 2,1012,20,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 3,1013,10,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 4,1013,15,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 5,0,33,OrderSide::Sell,OrderType::Market });
    }

    TYPED_TEST(OrdersMatcherTestsFixture, OneMarketSellOrderCoversOneLimitBuyFully_CorrectTradesPriceAndSequence)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(this->handler, handleTrade(Trade{ 10, 13, 5, 2040 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 12, 14, 5, 2035 })).Times(1);

        this->matcher.submit(Order{ 10,2040,5,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 11,2030,5,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 12,2035,5,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 13,0,5,OrderSide::Sell,OrderType::Market });
        this->matcher.submit(Order{ 14,0,5,OrderSide::Sell,OrderType::Market });
    }

    TYPED_TEST(OrdersMatcherTestsFixture, ManyLimitSellOrders_OneMarketBuyOrderCoversSeveralLimits_CheckTradesSequence)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(this->handler, handleTrade(Trade{ 4, 51, 12, 3900 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 2, 51, 12, 3950 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 1, 51, 6, 4000 })).Times(1);

        this->matcher.submit(Order{ 1,4000,12,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 2,3950,12,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 3,4050,12,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 4,3900,12,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 51,0,30,OrderSide::Buy,OrderType::Market });
    }

    TYPED_TEST(OrdersMatcherTestsFixture, OneMarketBuyOrderCoversOneLimitSellFully_CorrectTradesPriceAndSequence)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(this->handler, handleTrade(Trade{ 113, 115, 7, 80000 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 114, 116, 8, 85000 })).Times(1);

        this->matcher.submit(Order{ 112,90000,5,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 113,80000,7,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 114,85000,8,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 115,0,7,OrderSide::Buy,OrderType::Market });
        this->matcher.submit(Order{ 116,0,8,OrderSide::Buy,OrderType::Market });
    }
    
    TYPED_TEST(OrdersMatcherTestsFixture, LimitBuyOrderAboveMarket_PartiallyFilled)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(this->handler, handleTrade(Trade{ 1, 7, 4, 101 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 3, 7, 5, 102 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 2, 7, 6, 105 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 7, 8, 5, 110 })).Times(1);

        this->matcher.submit(Order{ 1,101,4,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 2,105,6,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 3,102,5,OrderSide::Sell,OrderType::Limit });

        this->matcher.submit(Order{ 4,99,4,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 5,98,5,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 6,97,6,OrderSide::Buy,OrderType::Limit });

        // buys all existing limit sell orders and creats limit buy order with remaining quantity
        this->matcher.submit(Order{ 7,110,20,OrderSide::Buy,OrderType::Limit });

        // covers created limit buy order
        this->matcher.submit(Order{ 8,0,5,OrderSide::Sell,OrderType::Market });
    }

    TYPED_TEST(OrdersMatcherTestsFixture, LimitSellOrderBelowMarket_PartiallyFilled)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(this->handler, handleTrade(Trade{ 4, 7 ,4, 99 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 5, 7 ,5, 98 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 6, 7 ,6, 97 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 7, 8, 5, 90 })).Times(1);

        this->matcher.submit(Order{ 1,101,4,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 2,105,6,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 3,102,5,OrderSide::Sell,OrderType::Limit });

        this->matcher.submit(Order{ 4,99,4,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 5,98,5,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 6,97,6,OrderSide::Buy,OrderType::Limit });

        // sells all existing limit buy orders and creats limit sell order with remaining quantity
        this->matcher.submit(Order{ 7,90,20,OrderSide::Sell,OrderType::Limit });

        // covers created limit sell order
        this->matcher.submit(Order{ 8,0,5,OrderSide::Buy,OrderType::Market });
    }

    TYPED_TEST(OrdersMatcherTestsFixture, LimitBuyOrderAboveMarket_FullyFilled)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(this->handler, handleTrade(Trade{ 1, 7, 4, 101 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 3, 7, 5, 102 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 2, 7, 6, 105 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 4, 8, 5, 99 })).Times(1);

        this->matcher.submit(Order{ 1,101,4,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 2,105,6,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 3,102,5,OrderSide::Sell,OrderType::Limit });

        this->matcher.submit(Order{ 4,99,5,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 5,98,5,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 6,97,5,OrderSide::Buy,OrderType::Limit });

        // buys all existing limit sell orders and creats limit buy order with remaining quantity
        this->matcher.submit(Order{ 7,110,15,OrderSide::Buy,OrderType::Limit });

        // doesn't meet any orders above initial limits in the book
        this->matcher.submit(Order{ 8,0,5,OrderSide::Sell,OrderType::Market });
    }

    TYPED_TEST(OrdersMatcherTestsFixture, LimitSellOrderBelowMarket_FullyFilled)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(this->handler, handleTrade(Trade{ 4, 7 ,4, 99 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 5, 7 ,5, 98 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 6, 7 ,6, 97 })).Times(1);
        EXPECT_CALL(this->handler, handleTrade(Trade{ 1, 8, 5, 101 })).Times(1);

        this->matcher.submit(Order{ 1,101,5,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 2,105,5,OrderSide::Sell,OrderType::Limit });
        this->matcher.submit(Order{ 3,102,5,OrderSide::Sell,OrderType::Limit });

        this->matcher.submit(Order{ 4,99,4,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 5,98,5,OrderSide::Buy,OrderType::Limit });
        this->matcher.submit(Order{ 6,97,6,OrderSide::Buy,OrderType::Limit });

        // sells all existing limit buy orders and creats limit sell order with remaining quantity
        this->matcher.submit(Order{ 7,90,15,OrderSide::Sell,OrderType::Limit });

        // doesn't meet any orders below initial limits in the book
        this->matcher.submit(Order{ 8,0,5,OrderSide::Buy,OrderType::Market });
    }
}