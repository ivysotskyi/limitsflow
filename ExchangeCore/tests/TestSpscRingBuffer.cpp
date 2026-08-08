#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <thread>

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
        constexpr uint32_t n = 1000000;
        SpscRingBuffer<uint32_t, 1024> buffer;

        std::atomic<bool> producerDone {false};
        std::vector<uint32_t> consumed;
        consumed.reserve(n);

        //push elements from one thread
        std::thread producer([&]()
        {
            for (uint32_t i = 0; i < n; ++i)
            {
                while (!buffer.push(i))
                {
                    std::this_thread::yield();
                }
            }

            producerDone.store(true, std::memory_order_release);
        });

        //read elements from other thread concurrently
        std::thread consumer([&]()
        {
            uint32_t value = 0;
            while (true)
            {
                if (buffer.pop(value))
                {
                    consumed.push_back(value);
                }
                else if (producerDone.load(std::memory_order_acquire)) {
                    break;
                }
                else
                {
                    std::this_thread::yield();
                }
            }
        });

        producer.join();
        consumer.join();

        //verify size, order, and values of the elements
        ASSERT_EQ(consumed.size(), n);
        for (uint32_t i = 0; i < n; ++i)
        {
            EXPECT_EQ(consumed[i], i);
        }
    }
}