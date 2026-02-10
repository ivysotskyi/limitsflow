#include <gtest/gtest.h>

#include "OrdersMatcher.h"

class OrdersMatcherTestsFeature : public ::testing::Test
{
protected:
    OrdersMatcherTestsFeature()
        : ordersMatcher(handler)
    {
    }

    void SetUp() override
    {
    }
    void TearDown() override
    {
    }

    TradeHandler handler = [this](const Trade& trade)
    {
        trades.push_back(trade);
    };

    std::vector<Trade> trades;
    OrdersMatcher ordersMatcher;

};

TEST_F(OrdersMatcherTestsFeature, ManyLimitBuyOrders_OneMarketOrderCoversSeveralLimits_CorrectTradesOrder) {
    OrdersMatcher matcher(handler);
    matcher.submit(Order{ 1,1011,5,OrderSide::Buy,OrderType::Limit });
    matcher.submit(Order{ 2,1012,20,OrderSide::Buy,OrderType::Limit });
    matcher.submit(Order{ 3,1013,10,OrderSide::Buy,OrderType::Limit });
    matcher.submit(Order{ 4,1013,15,OrderSide::Buy,OrderType::Limit });
    matcher.submit(Order{ 4,0,33,OrderSide::Sell,OrderType::Market });

    EXPECT_EQ(3, trades.size());

    EXPECT_EQ(3, trades[0].makerId);
    EXPECT_EQ(4, trades[1].makerId);
    EXPECT_EQ(2, trades[2].makerId);
}
