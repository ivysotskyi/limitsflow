#pragma once

#include "OrdersList.h"
#include <memory>

//this pool in not thread safe - so should be owned by OrdersMatcherArray, and used only from its thread
//it's possible to make it thread safe - so producer allocates orders, and pushes pointers to orders to the ring buffer
//And consumer thread pops order pointers, and frees them back to the pool after processing
//But that implementation is more complicated
class OrdersPool
{
public:
    OrdersPool(uint32_t maxOrders);
    inline OrderListNode* alloc();
    inline void free(OrderListNode* order);

private:
    std::unique_ptr<OrderListNode[]> _orders;
    //this pointer chain of free orders is not cache friendly
    //It could be quicker to have a separate array of free order indexes
    OrderListNode* _freeListHead;
};

inline OrdersPool::OrdersPool(uint32_t maxOrders)
    : _orders(std::make_unique<OrderListNode[]>(maxOrders))
    , _freeListHead(&_orders[0])
{
    //link all orders in the pool into a free list
    for (uint32_t i = 0; i < maxOrders - 1; ++i)
    {
        _orders[i].next = &_orders[i + 1];
    }
    _orders[maxOrders - 1].next = nullptr;
}

inline OrderListNode* OrdersPool::alloc()
{
    if (_freeListHead == nullptr)
    {
        return nullptr; // pool exhausted
    }

    OrderListNode* order = _freeListHead;
    _freeListHead = _freeListHead->next;
    // Clear linkage fields before returning to avoid leaking stale pointers
    order->next = nullptr;
    order->prev = nullptr;
    return order;
}

inline void OrdersPool::free(OrderListNode* order)
{
    order->next = _freeListHead;
    _freeListHead = order;
}
