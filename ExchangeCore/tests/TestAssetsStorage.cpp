#include <gtest/gtest.h>
#include "Asset.h"
#include "AssetsStorage.h"

#include <string>

namespace TestAssetsStorage
{
    //////////////////////////////
    //          Asset           //
    TEST(TestAsset, DefaultValues)
    {
        Asset asset;
        EXPECT_EQ(asset.id, 0u); // 0 is "no asset"
        EXPECT_TRUE(asset.name.empty());
        EXPECT_EQ(asset.scale, 1);
    }

    TEST(TestAsset, AggregateInitialization)
    {
        Asset btc{ 1, "BTC", 100000000 };
        EXPECT_EQ(btc.id, 1u);
        EXPECT_EQ(btc.name, "BTC");
        EXPECT_EQ(btc.scale, 100000000);
    }

    TEST(TestAsset, ScaledAmountFitsInt64)
    {
        // 1.5 BTC with scale 1e8 is stored as 150000000
        Asset btc{ 1, "BTC", 100000000 };
        int64_t amount = 3 * btc.scale / 2;
        EXPECT_EQ(amount, 150000000);
    }

    //////////////////////////////
    //       AssetsStorage      //
    struct TestAssetsStorageFixture : public ::testing::Test
    {
        AssetsStorage storage;
    };

    TEST_F(TestAssetsStorageFixture, EmptyStorageFindsNothing)
    {
        EXPECT_EQ(storage.findAsset("BTC"), nullptr);
        EXPECT_EQ(storage.findAsset(1u), nullptr);
        EXPECT_EQ(storage.findAsset(0u), nullptr);
        EXPECT_EQ(storage.findAsset(""), nullptr);
    }

    TEST_F(TestAssetsStorageFixture, AddAndFindByNameAndId)
    {
        ASSERT_TRUE(storage.addAsset({ 1, "BTC", 100000000 }));
        ASSERT_TRUE(storage.addAsset({ 2, "USD", 100 }));

        const Asset* byName = storage.findAsset("BTC");
        ASSERT_NE(byName, nullptr);
        EXPECT_EQ(byName->id, 1u);
        EXPECT_EQ(byName->name, "BTC");
        EXPECT_EQ(byName->scale, 100000000);

        const Asset* byId = storage.findAsset(2u);
        ASSERT_NE(byId, nullptr);
        EXPECT_EQ(byId->name, "USD");
        EXPECT_EQ(byId->scale, 100);

        // both lookups return the same stored object
        EXPECT_EQ(storage.findAsset("USD"), storage.findAsset(2u));
    }

    TEST_F(TestAssetsStorageFixture, FindByStringViewAndStdString)
    {
        ASSERT_TRUE(storage.addAsset({ 1, "EUR", 100 }));

        std::string name = "EUR";
        std::string_view view = name;
        EXPECT_NE(storage.findAsset(name), nullptr);
        EXPECT_NE(storage.findAsset(view), nullptr);
        EXPECT_EQ(storage.findAsset("EURUSD"), nullptr);
    }

    TEST_F(TestAssetsStorageFixture, NameLookupIsCaseSensitive)
    {
        ASSERT_TRUE(storage.addAsset({ 1, "BTC", 100000000 }));
        EXPECT_EQ(storage.findAsset("btc"), nullptr);
        EXPECT_EQ(storage.findAsset("BTC "), nullptr);
    }

    TEST_F(TestAssetsStorageFixture, UnknownAssetNotFound)
    {
        ASSERT_TRUE(storage.addAsset({ 1, "BTC", 100000000 }));
        EXPECT_EQ(storage.findAsset("ETH"), nullptr);
        EXPECT_EQ(storage.findAsset(42u), nullptr);
    }

    TEST_F(TestAssetsStorageFixture, RejectsInvalidAssets)
    {
        EXPECT_FALSE(storage.addAsset({ 0, "BTC", 100000000 }));  // id 0 is reserved
        EXPECT_FALSE(storage.addAsset({ 1, "", 100 }));           // empty name
        EXPECT_FALSE(storage.addAsset({ 2, "TSLA", 0 }));          // zero scale
        EXPECT_FALSE(storage.addAsset({ 3, "MMM", -100 }));       // negative scale
        EXPECT_FALSE(storage.addAsset(Asset{}));                  // default asset is invalid

        // nothing was stored
        EXPECT_EQ(storage.findAsset("BTC"), nullptr);
        EXPECT_EQ(storage.findAsset("TSLA"), nullptr);
        EXPECT_EQ(storage.findAsset("MMM"), nullptr);
        EXPECT_EQ(storage.findAsset(""), nullptr);
        EXPECT_EQ(storage.findAsset(3u), nullptr);
        EXPECT_EQ(storage.findAsset(2u), nullptr);
        EXPECT_EQ(storage.findAsset(1u), nullptr);
        EXPECT_EQ(storage.findAsset(0u), nullptr);
    }

    TEST_F(TestAssetsStorageFixture, MinimalValidAsset)
    {
        EXPECT_TRUE(storage.addAsset({ 1, "X", 1 }));
        EXPECT_NE(storage.findAsset("X"), nullptr);
    }

    TEST_F(TestAssetsStorageFixture, RejectsDuplicateId)
    {
        ASSERT_TRUE(storage.addAsset({ 1, "BTC", 100000000 }));
        EXPECT_FALSE(storage.addAsset({ 1, "ETH", 1000000000 }));

        EXPECT_EQ(storage.findAsset("ETH"), nullptr);
        // original is untouched
        const Asset* asset = storage.findAsset(1u);
        ASSERT_NE(asset, nullptr);
        EXPECT_EQ(asset->name, "BTC");
        EXPECT_EQ(asset->scale, 100000000);
    }

    TEST_F(TestAssetsStorageFixture, RejectsDuplicateName)
    {
        ASSERT_TRUE(storage.addAsset({ 1, "BTC", 100000000 }));
        EXPECT_FALSE(storage.addAsset({ 2, "BTC", 100 }));

        EXPECT_EQ(storage.findAsset(2u), nullptr);
        // original is untouched
        const Asset* asset = storage.findAsset("BTC");
        ASSERT_NE(asset, nullptr);
        EXPECT_EQ(asset->id, 1u);
        EXPECT_EQ(asset->scale, 100000000);
    }

    TEST_F(TestAssetsStorageFixture, RejectsExactDuplicate)
    {
        ASSERT_TRUE(storage.addAsset({ 1, "BTC", 100000000 }));
        EXPECT_FALSE(storage.addAsset({ 1, "BTC", 100000000 }));
    }

    TEST_F(TestAssetsStorageFixture, PointersStayValidAfterMoreAdds)
    {
        ASSERT_TRUE(storage.addAsset({ 500, "MMM", 100 }));
        const Asset* first = storage.findAsset("MMM");
        ASSERT_NE(first, nullptr);

        // add many assets, names sorting both before and after the first one
        for (uint32_t i = 1; i <= 200; ++i)
            ASSERT_TRUE(storage.addAsset({ i, "A" + std::to_string(i), 100 }));
        for (uint32_t i = 1; i <= 200; ++i)
            ASSERT_TRUE(storage.addAsset({ 1000 + i, "Z" + std::to_string(i), 100 }));

        EXPECT_EQ(storage.findAsset("MMM"), first);
        EXPECT_EQ(storage.findAsset(500u), first);
        EXPECT_EQ(first->id, 500u);
        EXPECT_EQ(first->name, "MMM");

        // spot check the rest
        ASSERT_NE(storage.findAsset(137u), nullptr);
        EXPECT_EQ(storage.findAsset(137u)->name, "A137");
        ASSERT_NE(storage.findAsset("Z42"), nullptr);
        EXPECT_EQ(storage.findAsset("Z42")->id, 1042u);
    }

    TEST_F(TestAssetsStorageFixture, LargeIdAndScale)
    {
        const uint32_t maxId = UINT32_MAX;
        const int64_t bigScale = 1000000000000000000; // 1e18
        ASSERT_TRUE(storage.addAsset({ maxId, "BIG", bigScale }));

        const Asset* asset = storage.findAsset(maxId);
        ASSERT_NE(asset, nullptr);
        EXPECT_EQ(asset->name, "BIG");
        EXPECT_EQ(asset->scale, bigScale);
    }
}
