#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "SpscRingBuffer.h"

namespace TestSpscRingBuffer
{
    TEST(SpscRingBufferTest, PushPopSingleElement)
    {
        SpscRingBuffer<int, 8> buffer;

        EXPECT_TRUE(buffer.push(10));

        int value = 0;
        EXPECT_TRUE(buffer.pop(value));
        EXPECT_EQ(value, 10);
    }

    TEST(SpscRingBufferTest, PushPopFullRing)
    {
        SpscRingBuffer<int, 4> buffer;

        EXPECT_TRUE(buffer.push(1));
        EXPECT_TRUE(buffer.push(2));
        EXPECT_TRUE(buffer.push(3));
        EXPECT_FALSE(buffer.push(4)); //one slot reserved

        int value = 0;
        EXPECT_TRUE(buffer.pop(value));
        EXPECT_EQ(value, 1);
        EXPECT_TRUE(buffer.pop(value));
        EXPECT_EQ(value, 2);
        EXPECT_TRUE(buffer.pop(value));
        EXPECT_EQ(value, 3);
        EXPECT_FALSE(buffer.pop(value));
    }

    TEST(SpscRingBufferTest, ProducerConsumerDifferentThreads)
    {
        //TBD
    }
}