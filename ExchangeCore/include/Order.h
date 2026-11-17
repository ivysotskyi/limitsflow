#pragma once

#include <cstdint>
#include <cstddef>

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

	// the pair of wallets this order trades with (Wallet::id)
	uint64_t baseWalletId = 0;
	uint64_t quoteWalletId = 0;
};


