#pragma once

#include "Order.h"
#include "Trade.h"

#include <deque>
#include <map>

class OrdersMatcher
{
public:
	OrdersMatcher(TradeHandler onTrade);

	void submit(const Order& order);
private:

	std::map<int64_t, std::deque<Order>, std::greater<>> _bids;
	std::map<int64_t, std::deque<Order>> _asks;

	TradeHandler _onTrade;
};