#pragma once

#include <cstdint>

struct Trade
{
	std::uint64_t makerId = 0; // Order::id
	std::uint64_t takerId = 0; // Order::id
	double traded = 0;
	double price = 0;

	bool operator == (const Trade&) const;
};
