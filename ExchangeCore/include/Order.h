#pragma once

#include <cstdint>
#include <cstddef>
#include <memory>

enum class OrderSide {
	Sell = 1,
	Buy = 2
};

enum class OrderType {
	Limit = 1,
	Market = 2
};

struct Order
{
	std::uint64_t id = 0;
	//should we make price and quantity unsigned?
	int64_t price = 0;
	int64_t quantity = 0;
	OrderSide side = OrderSide::Buy;
	OrderType type = OrderType::Limit;

	Order* next = nullptr;
	Order* prev = nullptr;
};

//this pool in not thread safe - so should be owned by OrdersMatcherArray, and used only from its thread
//it's possible to make it thread safe - so producer allocates orders, and pushes pointers to orders to the ring buffer
//And consumer thread pops order pointers, and frees them back to the pool after processing
//But that implementation is more complicated
template <size_t MaxOrders>
class OrdersPool
{
public:
    OrdersPool();
    inline Order* alloc();
    inline void free(Order* order);

private:
    std::unique_ptr<Order[]> _ordersArrPtr;
    Order* _orders; // pointer for array above for convenience
    //this pointer chain of free orders is not cache friendly
    //It could be quicker to have a separate array of free order indexes
    Order* _freeListHead;
};

template<size_t MaxOrders>
inline OrdersPool<MaxOrders>::OrdersPool()
    : _ordersArrPtr(std::make_unique<Order[]>(MaxOrders))
    , _orders(_ordersArrPtr.get())
    , _freeListHead(&_orders[0])
{
    //link all orders in the pool into a free list
    for (size_t i = 0; i < MaxOrders - 1; ++i)
    {
        _orders[i].next = &_orders[i + 1];
    }
    _orders[MaxOrders - 1].next = nullptr;
}

template<size_t MaxOrders>
inline Order* OrdersPool<MaxOrders>::alloc()
{
    if (_freeListHead == nullptr)
    {
        return nullptr; // pool exhausted
    }

    Order* order = _freeListHead;
    _freeListHead = _freeListHead->next;
    return order;
}

template<size_t MaxOrders>
inline void OrdersPool<MaxOrders>::free(Order* order)
{
    order->next = _freeListHead;
    _freeListHead = order;
}
