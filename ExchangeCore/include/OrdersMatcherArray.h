#include "OrdersPool.h"
#include "Trade.h"
#include "PriceIndexTracker.h"

#include <algorithm>
#include <cstddef>
#include <memory>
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
    // internal pool size for intrusive nodes
    static constexpr size_t kPoolSize = PoolSize;

        OrdersMatcherArray(TradeHandler onTrade)
                : _onTrade(std::move(onTrade)), _minAskPrice(MaxPriceLevels), _maxBidPrice(std::numeric_limits<size_t>::max()),
                    _pool(std::make_unique<OrdersPool<kPoolSize>>())
        {
        }

    void submit(const Order& order)
    {
        // validate price range
        if (order.price < 0 || static_cast<size_t>(order.price) >= MaxPriceLevels)
            return;

        int64_t remaining = order.quantity;

        // choose opposite book and best-price tracker depending on side
        PriceLevel* oppositePriceLevel = (order.side == OrderSide::Buy) ? _asks : _bids;
        PriceLevel* ownPriceLevel = (order.side == OrderSide::Buy) ? _bids : _asks;
        size_t& bestPrice = (order.side == OrderSide::Buy) ? _minAskPrice : _maxBidPrice;
        OrderSide oppositeSide = (order.side == OrderSide::Buy) ? OrderSide::Sell : OrderSide::Buy;

        while (remaining > 0)
        {
            // no makers available
            if ((bestPrice >= MaxPriceLevels) || (!oppositePriceLevel[bestPrice].head))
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
                Trade t{ maker->order.id, order.id, maker->order.quantity, maker->order.price };
                remaining -= maker->order.quantity;

                //remove executed maker from the book
                popFront(oppositePriceLevel[bestPrice], bestPrice, oppositeSide);
                _onTrade(t);
            }
            else
            {
                Trade t{ maker->order.id, order.id, remaining, maker->order.price };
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
                if (order.price > _maxBidPrice || _maxBidPrice == std::numeric_limits<size_t>::max())
                    _maxBidPrice = order.price;
            }
            else
            {
                _askPriceIndexTracker.setPriceLevel(order.price);
                if (order.price < _minAskPrice || _minAskPrice == MaxPriceLevels)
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
            const uint32_t bestPrice = priceIdx
                ? _bidPriceIndexTracker.findPrevPriceLevel(priceIdx - 1)
                : std::numeric_limits<uint32_t>::max();

            _maxBidPrice = (bestPrice == std::numeric_limits<uint32_t>::max())
                ? std::numeric_limits<size_t>::max()
                : bestPrice;
        }
        else
        {
            const uint32_t bestPrice = _askPriceIndexTracker.findNextPriceLevel(priceIdx + 1);
            _minAskPrice = (bestPrice == std::numeric_limits<uint32_t>::max())
                ? MaxPriceLevels
                : bestPrice;
        }
    }

    void popFront(PriceLevel& priceLevel, size_t priceIdx, OrderSide side)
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

    PriceLevel _bids[MaxPriceLevels];
    PriceLevel _asks[MaxPriceLevels];
    
    PriceIndexTracker _bidPriceIndexTracker;
    PriceIndexTracker _askPriceIndexTracker;

    // best prices for O(1) matching
    size_t _minAskPrice = MaxPriceLevels;  // no asks if >= MaxPriceLevels
    size_t _maxBidPrice = std::numeric_limits<size_t>::max();  // no bids initially
    //pool of orders for intrusive linked lists - avoids dynamic memory reallocation
    std::unique_ptr<OrdersPool<kPoolSize>> _pool;
    TradeHandler _onTrade;
};