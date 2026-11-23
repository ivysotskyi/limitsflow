#include <gtest/gtest.h>

#include <algorithm>
#include <thread>
#include <vector>

#include "ProducerSlotAllocator.h"

namespace TestProducerSlotAllocator
{
    // A thread gets one slot on its first call and keeps it for later calls.
    TEST(ProducerSlotAllocatorTest, SameThread_CurrentThreadSlot_ReturnsSameSlot)
    {
        ProducerSlotAllocator allocator(4);
        uint32_t first = 99;
        uint32_t second = 99;

        ASSERT_TRUE(ProducerSlotAllocator::currentThreadSlot(allocator, first));
        ASSERT_TRUE(ProducerSlotAllocator::currentThreadSlot(allocator, second));
        EXPECT_EQ(first, second);
    }

    // Two threads must not get the same slot, because each slot is one ring.
    TEST(ProducerSlotAllocatorTest, TwoThreads_CurrentThreadSlot_DifferentSlots)
    {
        ProducerSlotAllocator allocator(4);
        uint32_t slotA = 99;
        uint32_t slotB = 99;

        std::thread a([&] { ASSERT_TRUE(ProducerSlotAllocator::currentThreadSlot(allocator, slotA)); });
        std::thread b([&] { ASSERT_TRUE(ProducerSlotAllocator::currentThreadSlot(allocator, slotB)); });
        a.join();
        b.join();

        EXPECT_NE(slotA, slotB);
    }

    TEST(ProducerSlotAllocatorTest, SingleThread_Claim_ReturnsSlotsInOrderThenFails)
    {
        ProducerSlotAllocator allocator(3);
        uint32_t slot = 99;

        EXPECT_TRUE(allocator.claim(slot));
        EXPECT_EQ(slot, 0u);
        EXPECT_TRUE(allocator.claim(slot));
        EXPECT_EQ(slot, 1u);
        EXPECT_TRUE(allocator.claim(slot));
        EXPECT_EQ(slot, 2u);

        // all slots taken: the caller must not share a ring, so the claim fails
        EXPECT_FALSE(allocator.claim(slot));
    }

    // Many threads race to claim. Exactly `count` of them must succeed,
    // and the slots they get must be unique and cover 0..count-1.
    TEST(ProducerSlotAllocatorTest, ManyThreads_Claim_ExactlyCountUniqueSlots)
    {
        constexpr uint32_t slotCount = 4;
        constexpr int threadCount = 200;

        ProducerSlotAllocator allocator(slotCount);
        std::vector<uint32_t> claimed;
        std::vector<bool> ok(threadCount, false);
        std::vector<uint32_t> slots(threadCount, 0);

        std::vector<std::thread> threads;
        for (int t = 0; t < threadCount; ++t)
            threads.emplace_back([&allocator, &ok, &slots, t]()
            {
                ok[t] = allocator.claim(slots[t]);
            });

        for (auto& th : threads)
            th.join();

        for (int t = 0; t < threadCount; ++t)
            if (ok[t])
            {
                claimed.push_back(slots[t]);
            }

        std::sort(claimed.begin(), claimed.end());

        ASSERT_EQ(claimed.size(), static_cast<size_t>(slotCount));
        for (uint32_t i = 0; i < slotCount; ++i)
            EXPECT_EQ(claimed[i], i);
    }
}
