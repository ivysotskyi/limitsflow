#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "OrdersMatcher.h"

namespace TestOrdersMatcher
{

    using ::testing::StrictMock;
    using ::testing::InSequence;

    class MockTradeHandler
    {
    public:
        MOCK_METHOD(void, handleTrade, (const Trade& trade), ());
    };

    class OrdersMatcherTestsFeature : public ::testing::Test
    {
    protected:
        OrdersMatcherTestsFeature()
            : matcher([this](const Trade& trade) { handler.handleTrade(trade); })
        {
        }

    protected:
        StrictMock<MockTradeHandler> handler;
        OrdersMatcher matcher;

    };

    TEST_F(OrdersMatcherTestsFeature, ManyLimitBuyOrders_OneMarketSellOrderCoversSeveralLimits_CheckTradesSequence)
    {
		InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(handler, handleTrade(Trade{ 3, 5, 10, 1013 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 4, 5, 15, 1013 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 2, 5, 8, 1012 })).Times(1);

        matcher.submit(Order{ 1,1011,5,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 2,1012,20,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 3,1013,10,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 4,1013,15,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 5,0,33,OrderSide::Sell,OrderType::Market });
    }

    TEST_F(OrdersMatcherTestsFeature, OneMarketSellOrderCoversOneLimitBuyFully_CorrectTradesPriceAndSequence)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(handler, handleTrade(Trade{ 10, 13, 5, 2040 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 12, 14, 5, 2035 })).Times(1);

        matcher.submit(Order{ 10,2040,5,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 11,2030,5,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 12,2035,5,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 13,0,5,OrderSide::Sell,OrderType::Market });
        matcher.submit(Order{ 14,0,5,OrderSide::Sell,OrderType::Market });
    }

    TEST_F(OrdersMatcherTestsFeature, ManyLimitSellOrders_OneMarketBuyOrderCoversSeveralLimits_CheckTradesSequence)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(handler, handleTrade(Trade{ 4, 51, 12, 3900 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 2, 51, 12, 3950 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 1, 51, 6, 4000 })).Times(1);

        matcher.submit(Order{ 1,4000,12,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 2,3950,12,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 3,4050,12,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 4,3900,12,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 51,0,30,OrderSide::Buy,OrderType::Market });
    }

    TEST_F(OrdersMatcherTestsFeature, OneMarketBuyOrderCoversOneLimitSellFully_CorrectTradesPriceAndSequence)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(handler, handleTrade(Trade{ 113, 115, 7, 80000 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 114, 116, 8, 85000 })).Times(1);

        matcher.submit(Order{ 112,90000,5,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 113,80000,7,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 114,85000,8,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 115,0,7,OrderSide::Buy,OrderType::Market });
        matcher.submit(Order{ 116,0,8,OrderSide::Buy,OrderType::Market });
    }
    
    TEST_F(OrdersMatcherTestsFeature, LimitBuyOrderAboveMarket_PartiallyFilled)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(handler, handleTrade(Trade{ 1, 7, 4, 101 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 3, 7, 5, 102 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 2, 7, 6, 105 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 7, 8, 5, 110 })).Times(1);

        matcher.submit(Order{ 1,101,4,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 2,105,6,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 3,102,5,OrderSide::Sell,OrderType::Limit });

        matcher.submit(Order{ 4,99,4,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 5,98,5,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 6,97,6,OrderSide::Buy,OrderType::Limit });

        // buys all existing limit sell orders and creats limit buy order with remaining quantity
        matcher.submit(Order{ 7,110,20,OrderSide::Buy,OrderType::Limit });

        // covers created limit buy order
        matcher.submit(Order{ 8,0,5,OrderSide::Sell,OrderType::Market });
    }

    TEST_F(OrdersMatcherTestsFeature, LimitSellOrderBelowMarket_PartiallyFilled)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(handler, handleTrade(Trade{ 4, 7 ,4, 99 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 5, 7 ,5, 98 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 6, 7 ,6, 97 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 7, 8, 5, 90 })).Times(1);

        matcher.submit(Order{ 1,101,4,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 2,105,6,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 3,102,5,OrderSide::Sell,OrderType::Limit });

        matcher.submit(Order{ 4,99,4,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 5,98,5,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 6,97,6,OrderSide::Buy,OrderType::Limit });

        // sells all existing limit buy orders and creats limit sell order with remaining quantity
        matcher.submit(Order{ 7,90,20,OrderSide::Sell,OrderType::Limit });

        // covers created limit sell order
        matcher.submit(Order{ 8,0,5,OrderSide::Buy,OrderType::Market });
    }

    TEST_F(OrdersMatcherTestsFeature, LimitBuyOrderAboveMarket_FullyFilled)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(handler, handleTrade(Trade{ 1, 7, 4, 101 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 3, 7, 5, 102 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 2, 7, 6, 105 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 4, 8, 5, 99 })).Times(1);

        matcher.submit(Order{ 1,101,4,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 2,105,6,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 3,102,5,OrderSide::Sell,OrderType::Limit });

        matcher.submit(Order{ 4,99,5,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 5,98,5,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 6,97,5,OrderSide::Buy,OrderType::Limit });

        // buys all existing limit sell orders and creats limit buy order with remaining quantity
        matcher.submit(Order{ 7,110,15,OrderSide::Buy,OrderType::Limit });

        // doesn't meet any orders above initial limits in the book
        matcher.submit(Order{ 8,0,5,OrderSide::Sell,OrderType::Market });
    }

    TEST_F(OrdersMatcherTestsFeature, LimitSellOrderBelowMarket_FullyFilled)
    {
        InSequence scopedSequence; // Enforce the order of function calls

        EXPECT_CALL(handler, handleTrade(Trade{ 4, 7 ,4, 99 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 5, 7 ,5, 98 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 6, 7 ,6, 97 })).Times(1);
        EXPECT_CALL(handler, handleTrade(Trade{ 1, 8, 5, 101 })).Times(1);

        matcher.submit(Order{ 1,101,5,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 2,105,5,OrderSide::Sell,OrderType::Limit });
        matcher.submit(Order{ 3,102,5,OrderSide::Sell,OrderType::Limit });

        matcher.submit(Order{ 4,99,4,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 5,98,5,OrderSide::Buy,OrderType::Limit });
        matcher.submit(Order{ 6,97,6,OrderSide::Buy,OrderType::Limit });

        // sells all existing limit buy orders and creats limit sell order with remaining quantity
        matcher.submit(Order{ 7,90,15,OrderSide::Sell,OrderType::Limit });

        // doesn't meet any orders below initial limits in the book
        matcher.submit(Order{ 8,0,5,OrderSide::Buy,OrderType::Market });
    }
}