#pragma once

#include "OrdersMatcher.h"

OrdersMatcher::OrdersMatcher(TradeHandler onTrade)
	: _onTrade(std::move(onTrade))
{
}

void OrdersMatcher::submit(const Order& order)
{
	if (order.side == OrderSide::Buy)
	{
		if (order.type == OrderType::Limit)
		{
			_bids[order.price].push_back(order);
		}
		else if (order.type == OrderType::Market)
		{
			double remainingQuantity = order.quantity;

			while (remainingQuantity > 0 && !_asks.empty())
			{
				auto itBestPrice = _asks.begin();
				auto& bestPriceQueue = itBestPrice->second;
				auto& maker = bestPriceQueue.front();

				if (remainingQuantity >= maker.quantity)
				{
					//fully complete maker order
					Trade trade{ maker.id, order.id, maker.quantity, maker.price };
					remainingQuantity -= maker.quantity;

					bestPriceQueue.pop_front();

					_onTrade(trade);

					if (bestPriceQueue.empty())
						_asks.erase(itBestPrice);
				}
				else
				{
					//fully complete taker order
					Trade trade{ maker.id, order.id, remainingQuantity, maker.price };
					maker.quantity -= remainingQuantity;
					remainingQuantity = 0;

					_onTrade(trade);
				}
			}
		}
	}
	else if (order.side == OrderSide::Sell)
	{
		if (order.type == OrderType::Limit)
		{
			_asks[order.price].push_back(order);
		}
		else if (order.type == OrderType::Market)
		{
			double remainingQuantity = order.quantity;

			while (remainingQuantity > 0 && !_bids.empty())
			{
				auto itBestPrice = _bids.begin();
				auto& bestPriceQueue = itBestPrice->second;
				auto& maker = bestPriceQueue.front();

				if (remainingQuantity >= maker.quantity)
				{
					// complets the maker order fully

					Trade trade{ maker.id, order.id, maker.quantity, maker.price };

					remainingQuantity -= maker.quantity;
					bestPriceQueue.pop_front();

					_onTrade(trade);

					if (bestPriceQueue.empty())
						_bids.erase(itBestPrice);
				}
				else
				{
					// partially completes the maker order

					Trade trade{ maker.id, order.id, remainingQuantity, maker.price };

					maker.quantity -= remainingQuantity;
					remainingQuantity = 0;

					_onTrade(trade);
				}
			}
		}
	}
}