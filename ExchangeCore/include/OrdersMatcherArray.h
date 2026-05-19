#include "Order.h"
#include "Trade.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>
#include <limits>

struct PriceLevel
{
    // oldest added order - first to execute
    Order* head = nullptr;
    // newest added order - quick add to the end of the queue
    Order* tail = nullptr;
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

        const size_t priceIdx = static_cast<size_t>(order.price);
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
                    appendToLevel(ownPriceLevel[priceIdx], remainingOrder);
                }
                return;
            }

            Order* maker = oppositePriceLevel[bestPrice].head;

            // enforce limit price bounds: buy taker only matches asks <= price, sell taker only matches bids >= price
            if (order.type == OrderType::Limit)
            {
                if (order.side == OrderSide::Buy && maker->price > order.price ||
                    order.side == OrderSide::Sell && maker->price < order.price)
                {
                    Order remainingOrder = order;
                    remainingOrder.quantity = remaining;
                    appendToLevel(ownPriceLevel[priceIdx], remainingOrder);
                    return;
                }
            }

            if (remaining >= maker->quantity)
            {
                Trade t{ maker->id, order.id, maker->quantity, maker->price };
                remaining -= maker->quantity;

                popFront(oppositePriceLevel[bestPrice], bestPrice, oppositeSide);
                _onTrade(t);
            }
            else
            {
                Trade t{ maker->id, order.id, remaining, maker->price };
                maker->quantity -= remaining;
                remaining = 0;
                _onTrade(t);
            }
        }
    }

private:
    // append a new node representing `order` to the given price level
    void appendToLevel(PriceLevel& priceLevel, const Order& order)
    {
        Order* node = _pool->alloc();
        if (!node) return; // pool exhausted. Worth adding some counter for this

        node->id = order.id;
        node->price = order.price;
        node->quantity = order.quantity;
        node->side = order.side;
        node->type = order.type;
        node->next = nullptr;
        node->prev = nullptr;

        size_t priceIdx = static_cast<size_t>(order.price);

        bool wasEmpty = (priceLevel.head == nullptr);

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
                if (_maxBidPrice == std::numeric_limits<size_t>::max() || priceIdx > _maxBidPrice)
                    _maxBidPrice = priceIdx;
            }
            else  // Sell
            {
                if (_minAskPrice == MaxPriceLevels || priceIdx < _minAskPrice)
                    _minAskPrice = priceIdx;
            }
        }
    }

    // remove and free the front node of a price level
    void popFront(PriceLevel& priceLevel, size_t priceIdx, OrderSide side)
    {
        auto node = priceLevel.head;
        if (!node) return;

        priceLevel.head = node->next;
        if (priceLevel.head)
            priceLevel.head->prev = nullptr;
        else
            priceLevel.tail = nullptr;

        // if level became empty, update best price trackers
        if (!priceLevel.head)
        {
            if (side == OrderSide::Sell && priceIdx == _minAskPrice)
            {
                // find next non-empty ask level
                // (O(n) lookup here - edge case is a big gap in price levels
                // and add/execute limit / market orders at the edge of the gap
                while (_minAskPrice < MaxPriceLevels && !_asks[_minAskPrice].head)
                    ++_minAskPrice;
            }
            else if (side == OrderSide::Buy && priceIdx == _maxBidPrice)
            {
                // find next non-empty bid level (downcount), or mark invalid if none
                if (priceIdx > 0)
                {
                    _maxBidPrice = priceIdx - 1;
                    while (_maxBidPrice > 0 && !_bids[_maxBidPrice].head)
                        --_maxBidPrice;
                }
                else
                {
                    _maxBidPrice = std::numeric_limits<size_t>::max();  // no more bids
                }
            }
        }

        _pool->free(node);
    }

    PriceLevel _bids[MaxPriceLevels];
    PriceLevel _asks[MaxPriceLevels];
    // best prices for O(1) matching
    size_t _minAskPrice = MaxPriceLevels;  // no asks if >= MaxPriceLevels
    size_t _maxBidPrice = static_cast<size_t>(-1);  // no bids initially
    //pool of orders for intrusive linked lists - avoids dynamic memory allocation
    std::unique_ptr<OrdersPool<kPoolSize>> _pool;
    TradeHandler _onTrade;
};