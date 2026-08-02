#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <thread>

#include "PriceIndexTracker.h"

namespace TestPriceIndexTracker
{
    TEST(PriceIndexTrackerTest, SetClearPriceLevels)
    {
        PriceIndexTracker priceIndexTracker;

        priceIndexTracker.setPriceLevel(1);
        priceIndexTracker.setPriceLevel(100);
        priceIndexTracker.setPriceLevel(200000);

        ASSERT_TRUE(priceIndexTracker.isPriceLevelSet(1));
        ASSERT_TRUE(priceIndexTracker.isPriceLevelSet(100));
        ASSERT_TRUE(priceIndexTracker.isPriceLevelSet(200000));

        ASSERT_FALSE(priceIndexTracker.isPriceLevelSet(0));
        ASSERT_FALSE(priceIndexTracker.isPriceLevelSet(50));
        ASSERT_FALSE(priceIndexTracker.isPriceLevelSet(99));

        priceIndexTracker.clearPriceLevel(100);
        priceIndexTracker.clearPriceLevel(200000);

        ASSERT_TRUE(priceIndexTracker.isPriceLevelSet(1));
        ASSERT_FALSE(priceIndexTracker.isPriceLevelSet(100));
        ASSERT_FALSE(priceIndexTracker.isPriceLevelSet(200000));
    }

    TEST(PriceIndexTrackerTest, FindNextPriceLevel)
    {
        PriceIndexTracker priceIndexTracker;

        priceIndexTracker.setPriceLevel(1);
        priceIndexTracker.setPriceLevel(3);
        priceIndexTracker.setPriceLevel(4);

        priceIndexTracker.setPriceLevel(63);
        priceIndexTracker.setPriceLevel(64);
        priceIndexTracker.setPriceLevel(66);

        priceIndexTracker.setPriceLevel(1000);
        priceIndexTracker.setPriceLevel(2000);
        priceIndexTracker.setPriceLevel(2001);
        priceIndexTracker.setPriceLevel(3000);

        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(0), 1);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(1), 1);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(2), 3);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(5), 63);

        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(100), 1000);

        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(999), 1000);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(1000), 1000);

        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(1001), 2000);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(2000), 2000);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(2001), 2001);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(2002), 3000);

        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(3002), std::numeric_limits<uint32_t>::max());
    }

    TEST(PriceIndexTrackerTest, FindPrevPriceLevel)
    {
        PriceIndexTracker priceIndexTracker;

        priceIndexTracker.setPriceLevel(1);
        priceIndexTracker.setPriceLevel(3);
        priceIndexTracker.setPriceLevel(4);

        priceIndexTracker.setPriceLevel(63);
        priceIndexTracker.setPriceLevel(64);
        priceIndexTracker.setPriceLevel(66);

        priceIndexTracker.setPriceLevel(1000);
        priceIndexTracker.setPriceLevel(2000);
        priceIndexTracker.setPriceLevel(2001);
        priceIndexTracker.setPriceLevel(3000);

        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(0), std::numeric_limits<uint32_t>::max());

        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(1), 1);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(2), 1);

        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(3), 3);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(4), 4);

        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(5), 4);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(6), 4);

        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(62), 4);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(63), 63);

        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(64), 64);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(65), 64);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(66), 66);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(67), 66);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(127), 66);

        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(500), 66);
    }

    TEST(PriceIndexTrackerTest, Overflows)
    {
        PriceIndexTracker priceIndexTracker;

        // Set levels near word boundaries and the end of the tracker range.
        priceIndexTracker.setPriceLevel(63);
        priceIndexTracker.setPriceLevel(64);
        priceIndexTracker.setPriceLevel(4095);
        priceIndexTracker.setPriceLevel(4096);
        priceIndexTracker.setPriceLevel(262143);

        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(62), 63);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(63), 63);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(64), 64);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(65), 4095);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(4095), 4095);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(4096), 4096);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(4097), 262143);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(262143), 262143);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(262144), std::numeric_limits<uint32_t>::max());
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(262145), std::numeric_limits<uint32_t>::max());

        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(262143), 262143);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(62), std::numeric_limits<uint32_t>::max());
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(0), std::numeric_limits<uint32_t>::max());
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(262142), 4096);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(4096), 4096);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(4095), 4095);
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(65), 64);

        priceIndexTracker.clearPriceLevel(262143);
        ASSERT_EQ(priceIndexTracker.findNextPriceLevel(4097), std::numeric_limits<uint32_t>::max());
        ASSERT_EQ(priceIndexTracker.findPrevPriceLevel(262143), 4096);
    }
}