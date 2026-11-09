#pragma once

#include <cstdint>
#include <functional>

struct Trade
{
	uint64_t makerId = 0; // Order::id
	uint64_t takerId = 0; // Order::id
	int64_t traded = 0;
	int64_t price = 0;
	// Wallet::id of the pair of wallets of each order
	uint64_t makerBaseWalletId = 0;
	uint64_t makerQuoteWalletId = 0;
	uint64_t takerBaseWalletId = 0;
	uint64_t takerQuoteWalletId = 0;

	bool operator == (const Trade&) const;
};

using TradeHandler = std::function<void(const Trade&)>;
