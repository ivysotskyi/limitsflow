#pragma once

#include <cstdint>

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
	int64_t price = 0;
	int64_t quantity = 0;
	OrderSide side = OrderSide::Buy;
	OrderType type = OrderType::Limit;
};
