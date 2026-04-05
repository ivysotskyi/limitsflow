#pragma once

#include <cstdint>

struct Trade
{
	uint64_t makerId = 0; // Order::id
	uint64_t takerId = 0; // Order::id
	int64_t traded = 0;
	int64_t price = 0;

	bool operator == (const Trade&) const;
};
