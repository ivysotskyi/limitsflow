#pragma once

#include "Order.h"

struct OrderListNode
{
    Order order;
    OrderListNode* next = nullptr;
    OrderListNode* prev = nullptr;
};
