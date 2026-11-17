#include "TickerEngine.h"

#include <iostream>

TickerEngine::TickerEngine()
    : _ordersMatcher([this](const Trade& t) {onTrade(t);})
{

}

void TickerEngine::run()
{
    Order order;

    //busy loop to read the orders
    while (_running)
    {
        if (_orderRing.pop(order))
        {
            if (!lockOrderFunds(order))
            {
                std::cerr << "order rejected: invalid wallets or not enough funds, orderId=" << order.id << std::endl;
                continue;
            }

            _taker = &order;
            _ordersMatcher.submit(order);
            releaseMarketOrderFunds(order);
        }
        //when we get to performance tests - no need to yield
        else
        {
            std::this_thread::yield();
        }
    }
}

void TickerEngine::onTrade(const Trade& t)
{
    settleTrade(t);
    _lastPrice.store(t.price, std::memory_order_release);
}

int64_t TickerEngine::toBaseAmount(int64_t quantity) const
{
    return quantity * _walletsConfig.baseAssetScale / _walletsConfig.quantityScale;
}

int64_t TickerEngine::toQuoteAmount(int64_t price, int64_t quantity) const
{
    return price * quantity * _walletsConfig.quoteAssetScale / (_walletsConfig.priceScale * _walletsConfig.quantityScale);
}

bool TickerEngine::lockOrderFunds(const Order& order)
{
    WalletsStorage* wallets = _walletsConfig.wallets;

    if (!wallets)
        return true;

    const auto baseWallet = wallets->findWallet(order.baseWalletId);
    const auto quoteWallet = wallets->findWallet(order.quoteWalletId);

    if (!baseWallet || baseWallet->assetId != _walletsConfig.baseAssetId ||
        !quoteWallet || quoteWallet->assetId != _walletsConfig.quoteAssetId)
        return false;

    if (order.type == OrderType::Market)
    {
        // Only the asset the order pays with is held, for the time of execution.
        // What is not spent is released in releaseMarketOrderFunds.
        if (order.side == OrderSide::Sell)
        {
            const int64_t baseAmount = toBaseAmount(order.quantity);

            if (!wallets->lock(order.baseWalletId, baseAmount))
                return false;

            _marketHeldBase = baseAmount;
            _marketHeldQuote = 0;
            return true;
        }

        // the cost of a market buy is unknown until it is matched, so all available quote is held
        _marketHeldBase = 0;
        _marketHeldQuote = wallets->lockAllAvailable(order.quoteWalletId);
        return true;
    }

    // a limit order locks only the asset it pays with, until it is executed
    if (order.side == OrderSide::Buy)
        return wallets->lock(order.quoteWalletId, toQuoteAmount(order.price, order.quantity));

    return wallets->lock(order.baseWalletId, toBaseAmount(order.quantity));
}

void TickerEngine::releaseMarketOrderFunds(const Order& order)
{
    if (!_walletsConfig.wallets || order.type != OrderType::Market)
        return;

    _walletsConfig.wallets->unlock(order.baseWalletId, _marketHeldBase);
    _walletsConfig.wallets->unlock(order.quoteWalletId, _marketHeldQuote);
}

void TickerEngine::settleTrade(const Trade& t)
{
    WalletsStorage* wallets = _walletsConfig.wallets;

    if (!wallets)
        return;

    const int64_t baseAmount = toBaseAmount(t.traded);
    const int64_t quoteAmount = toQuoteAmount(t.price, t.traded);
    const bool takerBuys = _taker->side == OrderSide::Buy;
    const bool takerIsMarket = _taker->type == OrderType::Market;

    int64_t& marketHeld = takerBuys ? _marketHeldQuote : _marketHeldBase;
    const int64_t marketPays = takerBuys ? quoteAmount : baseAmount;

    // the check on marketHeld keeps a market order away from funds locked by limit orders of the same wallet
    const bool settled = (!takerIsMarket || marketPays <= marketHeld) && wallets->settle(
        takerBuys ? t.makerBaseWalletId : t.takerBaseWalletId,
        takerBuys ? t.takerBaseWalletId : t.makerBaseWalletId,
        baseAmount,
        takerBuys ? t.takerQuoteWalletId : t.makerQuoteWalletId,
        takerBuys ? t.makerQuoteWalletId : t.takerQuoteWalletId,
        quoteAmount);

    if (!settled)
    {
        // TODO: the matcher has already filled this trade. It should stop when the taker runs out of funds
        std::cerr << "trade not settled: not enough funds, takerId=" << t.takerId << " makerId=" << t.makerId << std::endl;
        return;
    }

    if (takerIsMarket)
        marketHeld -= marketPays;
    else if (takerBuys)
        // locked at the limit price, but paid the better price of the maker: return the difference
        wallets->unlock(t.takerQuoteWalletId, toQuoteAmount(_taker->price, t.traded) - quoteAmount);
}