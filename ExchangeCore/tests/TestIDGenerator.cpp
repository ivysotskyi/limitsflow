#include <gtest/gtest.h>

#include <algorithm>
#include <thread>
#include <vector>

#include "IDGenerator.h"

namespace TestIDGenerator
{
    TEST(IDGeneratorTest, FreshGenerator_Next_ReturnsStartId)
    {
        IDGenerator gen(42);

        EXPECT_EQ(gen.next(), 42u);
    }

    TEST(IDGeneratorTest, FreshGenerator_Next_IncrementsByOne)
    {
        IDGenerator gen(1);

        EXPECT_EQ(gen.next(), 1u);
        EXPECT_EQ(gen.next(), 2u);
        EXPECT_EQ(gen.next(), 3u);
    }

    // Several threads call next() at the same time. Every ID must be unique,
    // and together they must form one contiguous range with no gaps.
    TEST(IDGeneratorTest, ManyThreads_Next_AllIdsUniqueAndContiguous)
    {
        constexpr int threadCount = 8;
        constexpr int idsPerThread = 10000;

        IDGenerator gen(100);
        std::vector<std::vector<uint64_t>> perThread(threadCount);

        std::vector<std::thread> threads;
        for (int t = 0; t < threadCount; ++t)
        {
            threads.emplace_back([&gen, &perThread, t]()
            {
                perThread[t].reserve(idsPerThread);
                for (int i = 0; i < idsPerThread; ++i)
                {
                    perThread[t].push_back(gen.next());
                }
            });
        }
        for (auto& th : threads)
        {
            th.join();
        }

        std::vector<uint64_t> all;
        all.reserve(threadCount * idsPerThread);
        for (const auto& ids : perThread)
        {
            all.insert(all.end(), ids.begin(), ids.end());
        }
        std::sort(all.begin(), all.end());

        ASSERT_EQ(all.size(), static_cast<size_t>(threadCount * idsPerThread));
        for (size_t i = 0; i < all.size(); ++i)
        {
            ASSERT_EQ(all[i], 100u + i) << "duplicate or gap at index " << i;
        }
    }
}
