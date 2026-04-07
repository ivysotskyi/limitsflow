#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "TickerContext.h"

namespace TestTickerContext
{
    struct TestConvertStrFloatNumToScaledInt : public ::testing::Test
    {
        int64_t outputNum = 0;
    };

    TEST_F(TestConvertStrFloatNumToScaledInt, SimplePositiveScenarios)
    {
        EXPECT_TRUE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "0", 1000));
        EXPECT_EQ(outputNum, 0);

        EXPECT_TRUE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "1", 1000));
        EXPECT_EQ(outputNum, 1000);

        EXPECT_TRUE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "123.456", 10000));
        EXPECT_EQ(outputNum, 1234560);

        EXPECT_TRUE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "0.123", 1000));
        EXPECT_EQ(outputNum, 123);

        EXPECT_TRUE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "48.482", 1000000));
        EXPECT_EQ(outputNum, 48482000);
    }

    TEST_F(TestConvertStrFloatNumToScaledInt, NegativeWrongChars)
    {
        EXPECT_FALSE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "-123.456", 1000));
        EXPECT_FALSE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "5.abc", 1000));
        EXPECT_FALSE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "abc", 1000));
        EXPECT_FALSE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "123.45.6", 1000));
        EXPECT_FALSE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "   5.1  ", 1000));
    }

    TEST_F(TestConvertStrFloatNumToScaledInt, Overflows)
    {
        EXPECT_TRUE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "0.00000000000000377", 100000000000000000));
        EXPECT_EQ(outputNum, 377);

        EXPECT_TRUE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "48.482000000000000000000000000000000000000000", 1000000));
        EXPECT_EQ(outputNum, 48482000);

        EXPECT_FALSE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "9223372036854775808543435", 1)); // Overflow

        EXPECT_FALSE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "922.3372036854775808543435", 100)); // Overflow
    }

    TEST_F(TestConvertStrFloatNumToScaledInt, EmptyString)
    {
        EXPECT_FALSE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "", 1000)); // Empty string
    }

    TEST_F(TestConvertStrFloatNumToScaledInt, TooPreciseNumbers)
    {
        EXPECT_TRUE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "8023.3716263", 1000)); // Empty string
        EXPECT_EQ(outputNum, 8023371);
    }

    TEST_F(TestConvertStrFloatNumToScaledInt, NonPowerOfTenScale)
    {
        EXPECT_TRUE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "8023.25", 4)); // Empty string
        EXPECT_EQ(outputNum, 32093);

        EXPECT_TRUE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "1.75", 4)); // Empty string
        EXPECT_EQ(outputNum, 7);

        EXPECT_TRUE(TickerContext::convertStrFloatNumToScaledInt(outputNum, "2.1", 5)); // Empty string
        EXPECT_EQ(outputNum, 10);
    }
}