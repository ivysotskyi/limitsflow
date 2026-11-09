#include <gtest/gtest.h>
#include "OrdersMatcher.h"
#include "OrdersMatcherArray.h"
#include "TickerEngine.h"
#include "Wallet.h"
#include "WalletsStorage.h"

#include <chrono>
#include <thread>

namespace TestTickerEngineWallets
{
    //////////////////////////////
    //   wallets in matchers    //
    TEST(TestWalletsInMatchers, OrdersMatcherPutsWalletsOfBothOrdersIntoTrade)
    {
        std::vector<Trade> trades;
        OrdersMatcher matcher([&](const Trade& t) { trades.push_back(t); });

        matcher.submit(Order{ 1, 100, 5, OrderSide::Sell, OrderType::Limit, 11, 12 });
        matcher.submit(Order{ 2, 100, 5, OrderSide::Buy, OrderType::Limit, 21, 22 });

        ASSERT_EQ(trades.size(), 1u);
        EXPECT_EQ(trades[0], (Trade{ 1, 2, 5, 100, 11, 12, 21, 22 }));
    }

    TEST(TestWalletsInMatchers, OrdersMatcherArrayPutsWalletsOfBothOrdersIntoTrade)
    {
        std::vector<Trade> trades;
        OrdersMatcherArray matcher([&](const Trade& t) { trades.push_back(t); }, 1000, 100);

        matcher.submit(Order{ 1, 100, 5, OrderSide::Sell, OrderType::Limit, 11, 12 });
        matcher.submit(Order{ 2, 100, 5, OrderSide::Buy, OrderType::Limit, 21, 22 });

        ASSERT_EQ(trades.size(), 1u);
        EXPECT_EQ(trades[0], (Trade{ 1, 2, 5, 100, 11, 12, 21, 22 }));
    }

    // BTCUSD: price tick 0.1 USD, lot 0.001 BTC, USD in cents, BTC in satoshi
    struct TestTickerEngineWallets : public ::testing::Test
    {
        static constexpr uint32_t kUsd = 1;
        static constexpr uint32_t kBtc = 2;

        static constexpr uint64_t kAliceUsd = 1;
        static constexpr uint64_t kAliceBtc = 2;
        static constexpr uint64_t kBobUsd = 3;
        static constexpr uint64_t kBobBtc = 4;

        static constexpr int64_t kInitialUsd = 10000000;  // 100000.00 USD
        static constexpr int64_t kInitialBtc = 100000000; // 1 BTC

        static constexpr int64_t kPrice50000 = 500000; // in ticks
        static constexpr int64_t kQuantity01 = 100;    // 0.1 BTC in lots
        static constexpr int64_t kSatoshi01 = 10000000;

        WalletsStorage wallets;
        TickerEngine engine;

        void SetUp() override
        {
            ASSERT_TRUE(wallets.addWallet({ kAliceUsd, kUsd, kInitialUsd }));
            ASSERT_TRUE(wallets.addWallet({ kAliceBtc, kBtc, kInitialBtc }));
            ASSERT_TRUE(wallets.addWallet({ kBobUsd, kUsd, kInitialUsd }));
            ASSERT_TRUE(wallets.addWallet({ kBobBtc, kBtc, kInitialBtc }));

            engine.useWallets({ &wallets, kBtc, kUsd, 100000000, 100, 10, 1000 });
            engine.start();
        }

        void TearDown() override
        {
            engine.stop();
        }

        static Order aliceOrder(uint64_t id, int64_t price, int64_t quantity, OrderSide side, OrderType type)
        {
            return Order{ id, price, quantity, side, type, kAliceBtc, kAliceUsd };
        }

        static Order bobOrder(uint64_t id, int64_t price, int64_t quantity, OrderSide side, OrderType type)
        {
            return Order{ id, price, quantity, side, type, kBobBtc, kBobUsd };
        }

        void push(const Order& order)
        {
            ASSERT_TRUE(engine.getRing().push(order));
        }

        bool hasBalances(uint64_t id, int64_t available, int64_t locked) const
        {
            const auto wallet = wallets.findWallet(id);
            return wallet && wallet->available == available && wallet->locked == locked;
        }

        // the engine runs on its own thread: wait until it reaches the expected final state
        bool waitForBalances(uint64_t id, int64_t available, int64_t locked) const
        {
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);

            while (std::chrono::steady_clock::now() < deadline)
            {
                if (hasBalances(id, available, locked))
                    return true;

                std::this_thread::yield();
            }

            return hasBalances(id, available, locked);
        }

        // Orders are processed in sequence. Once this order locks 0.1 BTC of Bob,
        // all orders pushed before it have been processed completely.
        void waitForEarlierOrders(uint64_t id)
        {
            const auto before = *wallets.findWallet(kBobBtc);
            push(bobOrder(id, 9000000, kQuantity01, OrderSide::Sell, OrderType::Limit));
            ASSERT_TRUE(waitForBalances(kBobBtc, before.available - kSatoshi01, before.locked + kSatoshi01));
        }
    };

    TEST_F(TestTickerEngineWallets, LimitSellLocksOnlyBase)
    {
        push(aliceOrder(1, kPrice50000, kQuantity01, OrderSide::Sell, OrderType::Limit));

        EXPECT_TRUE(waitForBalances(kAliceBtc, kInitialBtc - kSatoshi01, kSatoshi01));
        EXPECT_TRUE(hasBalances(kAliceUsd, kInitialUsd, 0));
    }

    TEST_F(TestTickerEngineWallets, LimitBuyLocksOnlyQuote)
    {
        push(aliceOrder(1, kPrice50000, kQuantity01, OrderSide::Buy, OrderType::Limit));

        // 0.1 BTC * 50000 USD = 5000.00 USD
        EXPECT_TRUE(waitForBalances(kAliceUsd, kInitialUsd - 500000, 500000));
        EXPECT_TRUE(hasBalances(kAliceBtc, kInitialBtc, 0));
    }

    TEST_F(TestTickerEngineWallets, LimitOrdersExchangeAssets)
    {
        push(aliceOrder(1, kPrice50000, kQuantity01, OrderSide::Sell, OrderType::Limit));
        push(bobOrder(2, kPrice50000, kQuantity01, OrderSide::Buy, OrderType::Limit));

        EXPECT_TRUE(waitForBalances(kBobBtc, kInitialBtc + kSatoshi01, 0));
        EXPECT_TRUE(waitForBalances(kBobUsd, kInitialUsd - 500000, 0));
        EXPECT_TRUE(waitForBalances(kAliceBtc, kInitialBtc - kSatoshi01, 0));
        EXPECT_TRUE(waitForBalances(kAliceUsd, kInitialUsd + 500000, 0));
    }

    TEST_F(TestTickerEngineWallets, PartialFillKeepsRestLocked)
    {
        push(aliceOrder(1, kPrice50000, 3 * kQuantity01, OrderSide::Sell, OrderType::Limit));
        push(bobOrder(2, kPrice50000, kQuantity01, OrderSide::Buy, OrderType::Limit));

        EXPECT_TRUE(waitForBalances(kAliceBtc, kInitialBtc - 3 * kSatoshi01, 2 * kSatoshi01));
        EXPECT_TRUE(waitForBalances(kAliceUsd, kInitialUsd + 500000, 0));
    }

    TEST_F(TestTickerEngineWallets, LimitBuyGetsBackDifferenceWhenFilledAtBetterPrice)
    {
        push(aliceOrder(1, kPrice50000, kQuantity01, OrderSide::Sell, OrderType::Limit));
        // Bob is ready to pay 51000, but pays the 50000 of the maker
        push(bobOrder(2, 510000, kQuantity01, OrderSide::Buy, OrderType::Limit));

        EXPECT_TRUE(waitForBalances(kBobUsd, kInitialUsd - 500000, 0));
    }

    TEST_F(TestTickerEngineWallets, MarketBuyPaysAndReleasesBothWallets)
    {
        push(aliceOrder(1, kPrice50000, kQuantity01, OrderSide::Sell, OrderType::Limit));
        push(bobOrder(2, 0, kQuantity01, OrderSide::Buy, OrderType::Market));

        EXPECT_TRUE(waitForBalances(kBobUsd, kInitialUsd - 500000, 0));
        EXPECT_TRUE(waitForBalances(kBobBtc, kInitialBtc + kSatoshi01, 0));
    }

    TEST_F(TestTickerEngineWallets, MarketSellPaysAndReleasesBothWallets)
    {
        push(aliceOrder(1, kPrice50000, kQuantity01, OrderSide::Buy, OrderType::Limit));
        push(bobOrder(2, 0, kQuantity01, OrderSide::Sell, OrderType::Market));

        EXPECT_TRUE(waitForBalances(kBobBtc, kInitialBtc - kSatoshi01, 0));
        EXPECT_TRUE(waitForBalances(kBobUsd, kInitialUsd + 500000, 0));
    }

    TEST_F(TestTickerEngineWallets, MarketOrderWithoutLiquidityReleasesBothWallets)
    {
        push(aliceOrder(1, 0, kQuantity01, OrderSide::Buy, OrderType::Market));
        waitForEarlierOrders(2);

        EXPECT_TRUE(hasBalances(kAliceUsd, kInitialUsd, 0));
        EXPECT_TRUE(hasBalances(kAliceBtc, kInitialBtc, 0));
    }

    TEST_F(TestTickerEngineWallets, MarketOrderCannotSpendFundsLockedByLimitOrders)
    {
        // Alice locks 90000.00 of her 100000.00 USD
        push(aliceOrder(1, 900000, 1000, OrderSide::Buy, OrderType::Limit));
        // Bob offers 0.5 BTC at 95000, it does not cross the bid of Alice at 90000
        push(bobOrder(2, 950000, 500, OrderSide::Sell, OrderType::Limit));
        ASSERT_TRUE(waitForBalances(kAliceUsd, 1000000, 9000000));
        ASSERT_TRUE(waitForBalances(kBobBtc, 50000000, 50000000));

        // costs 47500.00 USD, Alice has only 10000.00 USD free
        push(aliceOrder(3, 0, 500, OrderSide::Buy, OrderType::Market));
        waitForEarlierOrders(4);

        EXPECT_TRUE(hasBalances(kAliceUsd, 1000000, 9000000));
        EXPECT_TRUE(hasBalances(kAliceBtc, kInitialBtc, 0));
        EXPECT_TRUE(hasBalances(kBobUsd, kInitialUsd, 0));
    }

    TEST_F(TestTickerEngineWallets, OrderWithNotEnoughFundsIsRejected)
    {
        // 2 BTC is more than Alice has
        push(aliceOrder(1, kPrice50000, 2000, OrderSide::Sell, OrderType::Limit));
        waitForEarlierOrders(2);

        EXPECT_TRUE(hasBalances(kAliceBtc, kInitialBtc, 0));
    }

    TEST_F(TestTickerEngineWallets, OrderWithUnknownWalletIsRejected)
    {
        push(Order{ 1, kPrice50000, kQuantity01, OrderSide::Buy, OrderType::Limit, 99, kAliceUsd });
        waitForEarlierOrders(2);

        EXPECT_TRUE(hasBalances(kAliceUsd, kInitialUsd, 0));
    }

    TEST_F(TestTickerEngineWallets, OrderWithWalletOfWrongAssetIsRejected)
    {
        // USD wallet is passed as the base (BTC) wallet
        push(Order{ 1, kPrice50000, kQuantity01, OrderSide::Buy, OrderType::Limit, kBobUsd, kAliceUsd });
        waitForEarlierOrders(2);

        EXPECT_TRUE(hasBalances(kAliceUsd, kInitialUsd, 0));
    }

    TEST(TestTickerEngineNoWallets, OrdersAreMatchedWhenWalletsAreNotUsed)
    {
        TickerEngine engine;
        engine.start();

        ASSERT_TRUE(engine.getRing().push(Order{ 1, 100, 5, OrderSide::Buy, OrderType::Limit }));
        ASSERT_TRUE(engine.getRing().push(Order{ 2, 0, 1, OrderSide::Sell, OrderType::Market }));

        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        while (engine.readState() != 100 && std::chrono::steady_clock::now() < deadline)
            std::this_thread::yield();

        EXPECT_EQ(engine.readState(), 100);

        engine.stop();
    }
}
