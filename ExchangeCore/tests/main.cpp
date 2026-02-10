#include <iostream>

#include "OrdersMatcher.h"

template <typename T>
void testExpectEq(T expected, T actual, const char* valueName = nullptr)
{
    if (expected == actual)
    {
        std::cout << "OK! ";
        if (valueName)
            std::cout << valueName << ": ";
        std::cout << actual << " == " << expected;
    }
    else
    {
        std::cout << "FAILED! ";
        if (valueName)
            std::cout << valueName << " ";
        std::cout << "Expected: " << expected;
        std::cout << " Actual: " << actual;
    }
    std::cout << std::endl;
}

int main()
{
    std::vector<Trade> trades;

    TradeHandler handler = [&trades](const Trade& trade)
        {
            std::cout << "Traded! "
                "takerid=" << trade.takerId <<
                " makerid=" << trade.makerId <<
                " traded=" << trade.traded <<
                " price=" << trade.price << std::endl;
            trades.push_back(trade);
        };

    OrdersMatcher matcher(handler);
    matcher.submit(Order{ 1,1011,5,OrderSide::Buy,OrderType::Limit });
    matcher.submit(Order{ 2,1012,20,OrderSide::Buy,OrderType::Limit });
    matcher.submit(Order{ 3,1013,10,OrderSide::Buy,OrderType::Limit });
    matcher.submit(Order{ 4,1013,15,OrderSide::Buy,OrderType::Limit });
    matcher.submit(Order{ 4,0,33,OrderSide::Sell,OrderType::Market });

    testExpectEq(static_cast<std::size_t>(3), trades.size(), "num of trades");
    testExpectEq(3ull, trades[0].makerId, "trades[0].makerId");
    testExpectEq(4ull, trades[1].makerId, "trades[1].makerId");
    testExpectEq(2ull, trades[2].makerId, "trades[2].makerId");

    return 0;
}
