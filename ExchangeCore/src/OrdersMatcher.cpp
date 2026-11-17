#include "OrdersMatcher.h"

OrdersMatcher::OrdersMatcher(TradeHandler onTrade)
	: _onTrade(std::move(onTrade))
{
}

void OrdersMatcher::submit(const Order& order)
{
	if (order.side == OrderSide::Buy)
	{
		int64_t remainingQuantity = order.quantity;

		while (remainingQuantity > 0)
		{
			auto itBestPrice = _asks.begin();

			if (order.type == OrderType::Limit && (_asks.empty() || order.price < itBestPrice->first))
			{   // buy order is below the market -> add remaining quantity to orders book.
				_bids[order.price].emplace_back(order.id, order.price, remainingQuantity, order.side, order.type, order.baseWalletId, order.quoteWalletId);
				break;
			}
			else if (order.type == OrderType::Market && _asks.empty())
			{  // corner case : empty order book - no matching possible
				return;
			}

			auto& bestPriceQueue = itBestPrice->second;
			auto& maker = bestPriceQueue.front();

			if (remainingQuantity >= maker.quantity)
			{
				//fully complete maker order
				Trade trade{ maker.id, order.id, maker.quantity, maker.price, maker.baseWalletId, maker.quoteWalletId, order.baseWalletId, order.quoteWalletId };
				remainingQuantity -= maker.quantity;

				bestPriceQueue.pop_front();

				_onTrade(trade);

				if (bestPriceQueue.empty())
					_asks.erase(itBestPrice);
			}
			else
			{
				//fully complete taker order
				Trade trade{ maker.id, order.id, remainingQuantity, maker.price, maker.baseWalletId, maker.quoteWalletId, order.baseWalletId, order.quoteWalletId };
				maker.quantity -= remainingQuantity;
				remainingQuantity = 0;

				_onTrade(trade);
			}
		}
	}
	else if (order.side == OrderSide::Sell)
	{
		int64_t remainingQuantity = order.quantity;

		while (remainingQuantity > 0)
		{
			auto itBestPrice = _bids.begin();

			if (order.type == OrderType::Limit && (_bids.empty() || order.price > itBestPrice->first))
			{   // sell order is above the market -> add remaining quantity to orders book.
				_asks[order.price].emplace_back(order.id, order.price, remainingQuantity, order.side, order.type, order.baseWalletId, order.quoteWalletId);
				break;
			}
			else if (order.type == OrderType::Market && _bids.empty())
			{  // corner case : empty order book - no matching possible
				return;
			}

			auto& bestPriceQueue = itBestPrice->second;
			auto& maker = bestPriceQueue.front();

			if (remainingQuantity >= maker.quantity)
			{
				// complets the maker order fully

				Trade trade{ maker.id, order.id, maker.quantity, maker.price, maker.baseWalletId, maker.quoteWalletId, order.baseWalletId, order.quoteWalletId };

				remainingQuantity -= maker.quantity;
				bestPriceQueue.pop_front();

				_onTrade(trade);

				if (bestPriceQueue.empty())
					_bids.erase(itBestPrice);
			}
			else
			{
				// partially completes the maker order

				Trade trade{ maker.id, order.id, remainingQuantity, maker.price, maker.baseWalletId, maker.quoteWalletId, order.baseWalletId, order.quoteWalletId };

				maker.quantity -= remainingQuantity;
				remainingQuantity = 0;

				_onTrade(trade);
			}
		}
	}
}