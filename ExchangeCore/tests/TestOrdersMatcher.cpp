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

}