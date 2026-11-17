#pragma once

#include <thread>

#include "SpscRingBuffer.h"
#include "Order.h"
#include "OrdersMatcher.h"
#include "WalletsStorage.h"

const uint32_t kOrderRingSize = 1024;

// what TickerEngine needs to know to lock and exchange the assets of its ticker
struct TickerWalletsConfig
{
    // nullptr - wallets are not used, the engine only matches orders
    WalletsStorage* wallets = nullptr;
    uint32_t baseAssetId = 0;
    uint32_t quoteAssetId = 0;
    int64_t baseAssetScale = 1;
    int64_t quoteAssetScale = 1;
    int64_t priceScale = 1;
    int64_t quantityScale = 1;
};

// responsibilities of this class:
// run a separate thead with a matcher (for a separate ticker, initialized externally)
// accept orders from ring buffer and execute with matcher
// provide API to read the state of order book
class TickerEngine
{
public:
    TickerEngine();

    // must be called before start()
    void useWallets(const TickerWalletsConfig& config)
    {
        _walletsConfig = config;
    }

    void start()
    {
        _running = true;
        _thread = std::thread(&TickerEngine::run, this);
    }

    void stop()
    {
        _running = false;
        if (_thread.joinable())
        {
            _thread.join();
        }
    }

    SpscRingBuffer<Order, kOrderRingSize>& getRing()
    {
        return _orderRing;
    }

    //not sure this API should be part of this class
    //better to read the state from different thread - so that it does not slow down MatchingEngine
    int64_t readState() const
    {
        return _lastPrice.load(std::memory_order_acquire);
    }

private:
    void run();

    void onTrade(const Trade& t);

    // quantity and price of an order are in lots and ticks, balances of wallets are in smallest units of assets
    int64_t toBaseAmount(int64_t quantity) const;
    int64_t toQuoteAmount(int64_t price, int64_t quantity) const;

    // returns false if the order has to be rejected
    bool lockOrderFunds(const Order& order);
    void releaseMarketOrderFunds(const Order& order);
    void settleTrade(const Trade& t);

    TickerWalletsConfig _walletsConfig;

    // state of the order being executed. Touched only by the thread of this engine
    const Order* _taker = nullptr;
    // what a market order still holds in its wallets
    int64_t _marketHeldBase = 0;
    int64_t _marketHeldQuote = 0;

    //later - have ring of pointers to Orders. And pool of orders,
    //allocated statically (to avoid copying Order structure when pushing to ring)
    alignas(std::hardware_destructive_interference_size) SpscRingBuffer<Order, kOrderRingSize> _orderRing;
    alignas(std::hardware_destructive_interference_size) OrdersMatcher _ordersMatcher;

    //next steps here to optimize reading state by other threads:
    //sequence lock
    //double buffer pointer flip
    //tripple buffer
    //these would require performance unit test and measurements
    alignas(std::hardware_destructive_interference_size) std::atomic<int64_t> _lastPrice;

    std::thread _thread;
    std::atomic<bool> _running {false};

};