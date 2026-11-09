#include <gtest/gtest.h>
#include "Wallet.h"
#include "WalletsStorage.h"

#include <functional>
#include <vector>

namespace TestWalletsStorage
{
    //////////////////////////////
    //          Wallet          //
    TEST(TestWallet, DefaultValues)
    {
        Wallet wallet;
        EXPECT_EQ(wallet.id, 0u); // 0 is "no wallet"
        EXPECT_EQ(wallet.assetId, 0u);
        EXPECT_EQ(wallet.available, 0);
        EXPECT_EQ(wallet.locked, 0);
    }

    //////////////////////////////
    //      WalletsStorage      //
    struct TestWalletsStorageFixture : public ::testing::Test
    {
        static constexpr uint32_t kUsd = 1;
        static constexpr uint32_t kBtc = 2;

        // ids of wallets used in tests
        static constexpr uint64_t kBuyerUsd = 1;
        static constexpr uint64_t kBuyerBtc = 2;
        static constexpr uint64_t kSellerUsd = 3;
        static constexpr uint64_t kSellerBtc = 4;

        WalletsStorage storage;

        void addTradingWallets()
        {
            ASSERT_TRUE(storage.addWallet({ kBuyerUsd, kUsd, 1000, 500 }));
            ASSERT_TRUE(storage.addWallet({ kBuyerBtc, kBtc, 10, 0 }));
            ASSERT_TRUE(storage.addWallet({ kSellerUsd, kUsd, 2000, 0 }));
            ASSERT_TRUE(storage.addWallet({ kSellerBtc, kBtc, 20, 5 }));
        }

        void expectBalances(uint64_t id, int64_t available, int64_t locked) const
        {
            const auto wallet = storage.findWallet(id);
            ASSERT_TRUE(wallet.has_value());
            EXPECT_EQ(wallet->available, available);
            EXPECT_EQ(wallet->locked, locked);
        }
    };

    TEST_F(TestWalletsStorageFixture, FindsAddedWallet)
    {
        ASSERT_TRUE(storage.addWallet({ 7, kBtc, 100, 5 }));

        const auto wallet = storage.findWallet(7);
        ASSERT_TRUE(wallet.has_value());
        EXPECT_EQ(wallet->id, 7u);
        EXPECT_EQ(wallet->assetId, kBtc);
        EXPECT_EQ(wallet->available, 100);
        EXPECT_EQ(wallet->locked, 5);
    }

    TEST_F(TestWalletsStorageFixture, FindUnknownWalletReturnsNothing)
    {
        EXPECT_FALSE(storage.findWallet(1).has_value());
    }

    TEST_F(TestWalletsStorageFixture, RejectsInvalidWallets)
    {
        EXPECT_FALSE(storage.addWallet({ 0, kUsd, 100 }));   // no id
        EXPECT_FALSE(storage.addWallet({ 1, 0, 100 }));      // no asset
        EXPECT_FALSE(storage.addWallet({ 1, kUsd, -1 }));    // negative available
        EXPECT_FALSE(storage.addWallet({ 1, kUsd, 1, -1 })); // negative locked
        EXPECT_FALSE(storage.findWallet(1).has_value());
    }

    TEST_F(TestWalletsStorageFixture, RejectsDuplicateIdAndKeepsFirstWallet)
    {
        ASSERT_TRUE(storage.addWallet({ 1, kUsd, 100 }));
        EXPECT_FALSE(storage.addWallet({ 1, kBtc, 200 }));

        EXPECT_EQ(storage.findWallet(1)->assetId, kUsd);
        expectBalances(1, 100, 0);
    }

    TEST_F(TestWalletsStorageFixture, LockMovesAvailableToLocked)
    {
        storage.addWallet({ 1, kUsd, 100 });

        EXPECT_TRUE(storage.lock(1, 30));
        expectBalances(1, 70, 30);
    }

    TEST_F(TestWalletsStorageFixture, LockWholeAvailableIsAllowed)
    {
        storage.addWallet({ 1, kUsd, 100 });

        EXPECT_TRUE(storage.lock(1, 100));
        expectBalances(1, 0, 100);
    }

    TEST_F(TestWalletsStorageFixture, LockFailsWithoutChanges)
    {
        storage.addWallet({ 1, kUsd, 100 });

        EXPECT_FALSE(storage.lock(1, 101)); // more than available
        EXPECT_FALSE(storage.lock(1, -1));  // negative amount
        EXPECT_FALSE(storage.lock(2, 1));   // unknown wallet
        expectBalances(1, 100, 0);
    }

    TEST_F(TestWalletsStorageFixture, LockAllAvailableKeepsExistingLocked)
    {
        storage.addWallet({ 1, kUsd, 100, 40 });

        EXPECT_EQ(storage.lockAllAvailable(1), 100);
        expectBalances(1, 0, 140);
    }

    TEST_F(TestWalletsStorageFixture, LockAllAvailableOfUnknownWalletIsZero)
    {
        EXPECT_EQ(storage.lockAllAvailable(1), 0);
    }

    TEST_F(TestWalletsStorageFixture, UnlockMovesLockedToAvailable)
    {
        storage.addWallet({ 1, kUsd, 100, 40 });

        storage.unlock(1, 15);
        expectBalances(1, 115, 25);
    }

    TEST_F(TestWalletsStorageFixture, SettleExchangesBaseAndQuote)
    {
        addTradingWallets();

        EXPECT_TRUE(storage.settle(kSellerBtc, kBuyerBtc, 5, kBuyerUsd, kSellerUsd, 500));

        expectBalances(kSellerBtc, 20, 0);
        expectBalances(kBuyerBtc, 15, 0);
        expectBalances(kBuyerUsd, 1000, 0);
        expectBalances(kSellerUsd, 2500, 0);
    }

    TEST_F(TestWalletsStorageFixture, SettleWithNotEnoughLockedChangesNothing)
    {
        addTradingWallets();

        EXPECT_FALSE(storage.settle(kSellerBtc, kBuyerBtc, 6, kBuyerUsd, kSellerUsd, 500));   // base
        EXPECT_FALSE(storage.settle(kSellerBtc, kBuyerBtc, 5, kBuyerUsd, kSellerUsd, 501));   // quote

        expectBalances(kSellerBtc, 20, 5);
        expectBalances(kBuyerBtc, 10, 0);
        expectBalances(kBuyerUsd, 1000, 500);
        expectBalances(kSellerUsd, 2000, 0);
    }

    TEST_F(TestWalletsStorageFixture, SettleWithUnknownWalletChangesNothing)
    {
        addTradingWallets();

        EXPECT_FALSE(storage.settle(kSellerBtc, 99, 5, kBuyerUsd, kSellerUsd, 500));

        expectBalances(kSellerBtc, 20, 5);
        expectBalances(kBuyerUsd, 1000, 500);
    }
}
