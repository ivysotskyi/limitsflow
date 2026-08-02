#pragma once

#include "OrdersList.h"
#include <memory>

//this pool in not thread safe - so should be owned by OrdersMatcherArray, and used only from its thread
//it's possible to make it thread safe - so producer allocates orders, and pushes pointers to orders to the ring buffer
//And consumer thread pops order pointers, and frees them back to the pool after processing
//But that implementation is more complicated
template <uint32_t MaxOrders>
class OrdersPool
{
public:
    OrdersPool();
    inline OrderListNode* alloc();
    inline void free(OrderListNode* order);

private:
    std::unique_ptr<OrderListNode[]> _ordersArrPtr;
    OrderListNode* _orders; // pointer for array above for convenience
    //this pointer chain of free orders is not cache friendly
    //It could be quicker to have a separate array of free order indexes
    OrderListNode* _freeListHead;
};

template<uint32_t MaxOrders>
inline OrdersPool<MaxOrders>::OrdersPool()
    : _ordersArrPtr(std::make_unique<OrderListNode[]>(MaxOrders))
    , _orders(_ordersArrPtr.get())
    , _freeListHead(&_orders[0])
{
    //link all orders in the pool into a free list
    for (uint32_t i = 0; i < MaxOrders - 1; ++i)
    {
        _orders[i].next = &_orders[i + 1];
    }
    _orders[MaxOrders - 1].next = nullptr;
}

template<uint32_t MaxOrders>
inline OrderListNode* OrdersPool<MaxOrders>::alloc()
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

template<uint32_t MaxOrders>
inline void OrdersPool<MaxOrders>::free(OrderListNode* order)
{
    order->next = _freeListHead;
    _freeListHead = order;
}
