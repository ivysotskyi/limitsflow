#include "OrdersPool.h"
#include "PriceIndexTracker.h"
#include "Trade.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <memory>
#include <utility>

struct PriceLevel
{
    // oldest added order - first to execute
    OrderListNode* head = nullptr;
    // newest added order - quick add to the end of the queue
    OrderListNode* tail = nullptr;
};

class OrdersMatcherArray
{
public:

    OrdersMatcherArray(TradeHandler onTrade, uint32_t maxPriceLevels, uint32_t poolSize = 1000000u)
        : _onTrade(std::move(onTrade))
        , _maxPriceLevels(maxPriceLevels)
        , _bids(std::make_unique<PriceLevel[]>(maxPriceLevels))
        , _asks(std::make_unique<PriceLevel[]>(maxPriceLevels))
        , _minAskPrice(maxPriceLevels)
        , _maxBidPrice(std::numeric_limits<uint32_t>::max())
        , _pool(std::make_unique<OrdersPool>(poolSize))
    {
    }

    void submit(const Order& order)
    {
        // validate price range
        if (order.price < 0 || std::cmp_greater_equal(order.price, _maxPriceLevels))
            return;

        int64_t remaining = order.quantity;

        // choose opposite book and best-price tracker depending on side
        PriceLevel* oppositePriceLevel = (order.side == OrderSide::Buy) ? _asks.get() : _bids.get();
        PriceLevel* ownPriceLevel = (order.side == OrderSide::Buy) ? _bids.get() : _asks.get();
        uint32_t& bestPrice = (order.side == OrderSide::Buy) ? _minAskPrice : _maxBidPrice;
        OrderSide oppositeSide = (order.side == OrderSide::Buy) ? OrderSide::Sell : OrderSide::Buy;

        while (remaining > 0)
        {
            // no makers available
            if ((bestPrice >= _maxPriceLevels) || (!oppositePriceLevel[bestPrice].head))
            {
                if (order.type == OrderType::Limit)
                {
                    Order remainingOrder = order;
                    remainingOrder.quantity = remaining;
                    appendToLevel(ownPriceLevel[order.price], remainingOrder);
                }

                //market order with no makers available - siletly ignore
                return;
            }

            OrderListNode* maker = oppositePriceLevel[bestPrice].head;

            // append limit orders if they don't match the best price on the opposite side
            if (order.type == OrderType::Limit)
            {
                if (order.side == OrderSide::Buy && maker->order.price > order.price ||
                    order.side == OrderSide::Sell && maker->order.price < order.price)
                {
                    Order remainingOrder = order;
                    remainingOrder.quantity = remaining;
                    appendToLevel(ownPriceLevel[order.price], remainingOrder);
                    return;
                }
            }

            //execute limit/market order against the maker at best price
            if (remaining >= maker->order.quantity)
            {
                Trade t{ maker->order.id, order.id, maker->order.quantity, maker->order.price,
                    maker->order.baseWalletId, maker->order.quoteWalletId, order.baseWalletId, order.quoteWalletId };
                remaining -= maker->order.quantity;

                //remove executed maker from the book
                popFront(oppositePriceLevel[bestPrice], bestPrice, oppositeSide);
                _onTrade(t);
            }
            else
            {
                Trade t{ maker->order.id, order.id, remaining, maker->order.price,
                    maker->order.baseWalletId, maker->order.quoteWalletId, order.baseWalletId, order.quoteWalletId };
                maker->order.quantity -= remaining;
                remaining = 0;
                _onTrade(t);
            }
        }
    }

private:
    // append a new node representing `order` to the given price level
    void appendToLevel(PriceLevel& priceLevel, const Order& order)
    {
        OrderListNode* node = _pool->alloc();

        if (!node) // pool exhausted. Worth adding some counter for this
            return;

        node->order = order;

        //empty price level - need to update best price and set price level in tracker
        if (!priceLevel.head)
        {
            priceLevel.head = priceLevel.tail = node;

            if (order.side == OrderSide::Buy)
            {
                _bidPriceIndexTracker.setPriceLevel(order.price);
                if (order.price > _maxBidPrice || _maxBidPrice == std::numeric_limits<uint32_t>::max())
                    _maxBidPrice = order.price;
            }
            else
            {
                _askPriceIndexTracker.setPriceLevel(order.price);
                if (order.price < _minAskPrice || _minAskPrice == _maxPriceLevels)
                    _minAskPrice = order.price;
            }
        }
        else
        {
            node->prev = priceLevel.tail;
            priceLevel.tail->next = node;
            priceLevel.tail = node;
        }
    }

    void updateBestPrice(OrderSide side, uint32_t priceIdx)
    {
        if (side == OrderSide::Buy)
        {
            if (priceIdx == 0)
            {
                _maxBidPrice = std::numeric_limits<uint32_t>::max();
                return;
            }

            _maxBidPrice = _bidPriceIndexTracker.findPrevPriceLevel(priceIdx - 1);
            if (_maxBidPrice == std::numeric_limits<uint32_t>::max())
                _maxBidPrice = std::numeric_limits<uint32_t>::max();
        }
        else
        {
            _minAskPrice = _askPriceIndexTracker.findNextPriceLevel(priceIdx + 1);
            if (_minAskPrice == std::numeric_limits<uint32_t>::max())
                _minAskPrice = _maxPriceLevels;
        }
    }

    void popFront(PriceLevel& priceLevel, uint32_t priceIdx, OrderSide side)
    {
        OrderListNode* node = priceLevel.head;
        if (!node) return;

        // update head to the next node
        priceLevel.head = node->next;

        // head always has no previous node
        if (priceLevel.head)
            priceLevel.head->prev = nullptr;
        else
        // this was the last node at price level
        {    
            priceLevel.tail = nullptr;

            if (side == OrderSide::Buy)
            {
                _bidPriceIndexTracker.clearPriceLevel(priceIdx);
                if (priceIdx == _maxBidPrice)
                    updateBestPrice(side, priceIdx);
            }
            else
            {
                _askPriceIndexTracker.clearPriceLevel(priceIdx);
                if (priceIdx == _minAskPrice)
                    updateBestPrice(side, priceIdx);
            }
        }

        _pool->free(node);
    }

    const uint32_t _maxPriceLevels;  // maximum price levels for the order book
    std::unique_ptr<PriceLevel[]> _bids;
    std::unique_ptr<PriceLevel[]> _asks;

    PriceIndexTracker _bidPriceIndexTracker;
    PriceIndexTracker _askPriceIndexTracker;

    // best prices for O(1) matching
    uint32_t _minAskPrice;  // no asks if >= MaxPriceLevels
    uint32_t _maxBidPrice = std::numeric_limits<uint32_t>::max();  // no bids initially
    //pool of orders for intrusive linked lists - avoids dynamic memory reallocation
    std::unique_ptr<OrdersPool> _pool;
    TradeHandler _onTrade;
};

// helper class to pass parameters when we need to instantiate the class with specific template arguments.
// userful for testing different configurations of OrdersMatcherArray
template <uint32_t MaxPriceLevels, uint32_t PoolSize = 1000000u>
class OrdersMatcherArrayTemplate : public OrdersMatcherArray
{
public:
    OrdersMatcherArrayTemplate(TradeHandler onTrade)
        : OrdersMatcherArray(std::move(onTrade), MaxPriceLevels, PoolSize)
    {
    }
};