#include <gtest/gtest.h>

#include "OrdersPool.h"

using namespace std;

TEST(OrdersPoolTests, AllocFreeReuseBehavior)
{
    OrdersPool pool(4);

    OrderListNode* a = pool.alloc();
    OrderListNode* b = pool.alloc();
    OrderListNode* c = pool.alloc();
    OrderListNode* d = pool.alloc();

    // all allocated and distinct
    ASSERT_NE(a, nullptr);
    ASSERT_NE(b, nullptr);
    ASSERT_NE(c, nullptr);
    ASSERT_NE(d, nullptr);
    ASSERT_NE(a, b);
    ASSERT_NE(a, c);
    ASSERT_NE(a, d);
    ASSERT_NE(b, c);
    ASSERT_NE(b, d);
    ASSERT_NE(c, d);

    // pool exhausted
    OrderListNode* e = pool.alloc();
    ASSERT_EQ(e, nullptr);

    // free one and allocate - should reuse
    pool.free(b);
    OrderListNode* f = pool.alloc();
    ASSERT_EQ(f, b);

    // return the reused node back to the pool so all slots are free
    pool.free(f);

    // free all and allocate again - ensure we can allocate 4 elements
    pool.free(a);
    pool.free(c);
    pool.free(d);

    OrderListNode* p1 = pool.alloc();
    OrderListNode* p2 = pool.alloc();
    OrderListNode* p3 = pool.alloc();
    OrderListNode* p4 = pool.alloc();

    EXPECT_NE(p1, nullptr);
    EXPECT_NE(p2, nullptr);
    EXPECT_NE(p3, nullptr);
    EXPECT_NE(p4, nullptr);

    // now exhausted again
    EXPECT_EQ(pool.alloc(), nullptr);
}

TEST(OrdersPoolTests, AllocatedNodesAreDistinctAndStable)
{
    OrdersPool pool(3);

    auto p0 = pool.alloc();
    auto p1 = pool.alloc();
    auto p2 = pool.alloc();

    ASSERT_NE(p0, p1);
    ASSERT_NE(p1, p2);
    ASSERT_NE(p0, p2);

    // modify a field and free; after reuse the pointer should be same address
    p1->order.id = 42;
    pool.free(p1);

    auto p1b = pool.alloc();
    // pointer reused (LIFO) must equal previous freed pointer
    EXPECT_EQ(p1b, p1);
}

TEST(OrdersPoolTests, LifoFreeOrder)
{
    OrdersPool pool(4);
    auto a = pool.alloc();
    auto b = pool.alloc();
    auto c = pool.alloc();
    auto d = pool.alloc();

    pool.free(a);
    pool.free(b);
    pool.free(c);
    pool.free(d);

    // last freed should be returned first
    auto r1 = pool.alloc();
    auto r2 = pool.alloc();
    auto r3 = pool.alloc();
    auto r4 = pool.alloc();

    EXPECT_EQ(r1, d);
    EXPECT_EQ(r2, c);
    EXPECT_EQ(r3, b);
    EXPECT_EQ(r4, a);
}

TEST(OrdersPoolTests, EdgeSizeOne)
{
    OrdersPool pool(1);
    auto p = pool.alloc();
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(pool.alloc(), nullptr);
    pool.free(p);
    auto q = pool.alloc();
    EXPECT_EQ(q, p);
}

TEST(OrdersPoolTests, StressAllocFree)
{
    OrdersPool pool(64);
    for (int iter = 0; iter < 1000; ++iter)
    {
        std::vector<OrderListNode*> v;
        for (int i = 0; i < 64; ++i)
        {
            auto p = pool.alloc();
            v.push_back(p);
            ASSERT_NE(p, nullptr);
        }
        for (auto p : v) pool.free(p);
    }
}
