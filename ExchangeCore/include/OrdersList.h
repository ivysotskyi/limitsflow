#pragma once

#include "Order.h"

struct OrderListNode
{
    Order data;
    OrderListNode* next = nullptr;
    OrderListNode* prev = nullptr;
};
