#include "OrdersPool.h"
#include "Trade.h"
#include "PriceIndexTracker.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <set>
#include <utility>
#include <limits>

struct PriceLevel
{
    // oldest added order - first to execute
    OrderListNode* head = nullptr;
    // newest added order - quick add to the end of the queue
    OrderListNode* tail = nullptr;
};

template <size_t MaxPriceLevels, size_t PoolSize = 1000000u>
class OrdersMatcherArray
{
public:
    using PriceIndex = decltype(Order::price);
    static constexpr PriceIndex kNoPrice = std::numeric_limits<PriceIndex>::max();
    static_assert(MaxPriceLevels <= static_cast<size_t>(kNoPrice), "MaxPriceLevels must fit in PriceIndex");

    // internal pool size for intrusive nodes
    static constexpr size_t kPoolSize = PoolSize;

        OrdersMatcherArray(TradeHandler onTrade)
                : _onTrade(std::move(onTrade)), _minAskPrice(kNoPrice), _maxBidPrice(kNoPrice),
                    _pool(std::make_unique<OrdersPool<kPoolSize>>())
        {
        }

    void submit(const Order& order)
    {
        // validate price range
        if (order.price < 0 || static_cast<size_t>(order.price) >= MaxPriceLevels)
            return;

        const PriceIndex priceIdx = order.price;
        int64_t remaining = order.quantity;

        // choose opposite book and best-price tracker depending on side
        PriceLevel* oppositePriceLevel = (order.side == OrderSide::Buy) ? _asks : _bids;
        PriceLevel* ownPriceLevel = (order.side == OrderSide::Buy) ? _bids : _asks;
        PriceIndex& bestPrice = (order.side == OrderSide::Buy) ? _minAskPrice : _maxBidPrice;
        OrderSide oppositeSide = (order.side == OrderSide::Buy) ? OrderSide::Sell : OrderSide::Buy;

        while (remaining > 0)
        {
            // no makers available
            if ((bestPrice >= static_cast<PriceIndex>(MaxPriceLevels)) || (!oppositePriceLevel[static_cast<size_t>(bestPrice)].head))
            {
                if (order.type == OrderType::Limit)
                {
                    Order remainingOrder = order;
                    remainingOrder.quantity = remaining;
                    appendToLevel(ownPriceLevel[static_cast<size_t>(priceIdx)], remainingOrder);
                }
                return;
            }

            OrderListNode* maker = oppositePriceLevel[static_cast<size_t>(bestPrice)].head;

            // enforce limit price bounds: buy taker only matches asks <= price, sell taker only matches bids >= price
            if (order.type == OrderType::Limit)
            {
                if (order.side == OrderSide::Buy && maker->data.price > order.price ||
                    order.side == OrderSide::Sell && maker->data.price < order.price)
                {
                    Order remainingOrder = order;
                    remainingOrder.quantity = remaining;
                    appendToLevel(ownPriceLevel[static_cast<size_t>(priceIdx)], remainingOrder);
                    return;
                }
            }

            if (remaining >= maker->data.quantity)
            {
                Trade t{ maker->data.id, order.id, maker->data.quantity, maker->data.price };
                remaining -= maker->data.quantity;

                popFront(oppositePriceLevel[static_cast<size_t>(bestPrice)], bestPrice, oppositeSide);
                _onTrade(t);
            }
            else
            {
                Trade t{ maker->data.id, order.id, remaining, maker->data.price };
                maker->data.quantity -= remaining;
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

        node->data = order;
        node->next = nullptr;
        node->prev = nullptr;

        PriceIndex priceIdx = order.price;

        const bool wasEmpty = (priceLevel.head == nullptr);

        if (!priceLevel.head)
        {
            priceLevel.head = priceLevel.tail = node;
        }
        else
        {
            node->prev = priceLevel.tail;
            priceLevel.tail->next = node;
            priceLevel.tail = node;
        }

        // update best price tracking
        if (wasEmpty)
        {
            if (order.side == OrderSide::Buy)
            {
                _bidPriceIndexTracker.setPriceLevel(priceIdx);
                if (_maxBidPrice == kNoPrice || priceIdx > _maxBidPrice)
                    _maxBidPrice = priceIdx;
            }
            else
            {
                _askPriceIndexTracker.setPriceLevel(priceIdx);
                if (_minAskPrice == kNoPrice || priceIdx < _minAskPrice)
                    _minAskPrice = priceIdx;
            }
        }
    }

    void updateBestPrice(OrderSide side, PriceIndex priceIdx)
    {
        if (side == OrderSide::Buy)
        {
            if (priceIdx == 0)
            {
                _maxBidPrice = kNoPrice;
                return;
            }

            _maxBidPrice = _bidPriceIndexTracker.findPrevPriceLevel(priceIdx - 1);
            if (_maxBidPrice == kNoPrice)
                _maxBidPrice = kNoPrice;
        }
        else
        {
            _minAskPrice = _askPriceIndexTracker.findNextPriceLevel(priceIdx + 1);
            if (_minAskPrice == kNoPrice)
                _minAskPrice = kNoPrice;
        }
    }

    void popFront(PriceLevel& priceLevel, PriceIndex priceIdx, OrderSide side)
    {
        auto node = priceLevel.head;
        if (!node) return;

        priceLevel.head = node->next;
        if (priceLevel.head)
            priceLevel.head->prev = nullptr;
        else
            priceLevel.tail = nullptr;

        if (!priceLevel.head)
        {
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

    PriceLevel _bids[MaxPriceLevels];
    PriceLevel _asks[MaxPriceLevels];
    
    PriceIndexTracker _bidPriceIndexTracker;
    PriceIndexTracker _askPriceIndexTracker;

    // best prices for O(1) matching
    PriceIndex _minAskPrice = kNoPrice;  // no asks initially
    PriceIndex _maxBidPrice = kNoPrice;  // no bids initially
    //pool of orders for intrusive linked lists - avoids dynamic memory reallocation
    std::unique_ptr<OrdersPool<kPoolSize>> _pool;
    TradeHandler _onTrade;
};