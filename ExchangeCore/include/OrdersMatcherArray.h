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
    // next non-empty price level (cached for O(1) best-price jump in popFront)
    size_t nextNonEmpty = std::numeric_limits<size_t>::max();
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

        // update best price tracking and maintain nextNonEmpty pointers
        if (wasEmpty)
        {
            if (order.side == OrderSide::Buy)
            {
                priceLevel.nextNonEmpty = _maxBidPrice;  // new level points to old best
                if (_maxBidPrice == std::numeric_limits<size_t>::max() || priceIdx > _maxBidPrice)
                    _maxBidPrice = priceIdx;  // this level becomes new best
            }
            else  // Sell
            {
                priceLevel.nextNonEmpty = _minAskPrice;  // new level points to old best
                if (_minAskPrice == MaxPriceLevels || priceIdx < _minAskPrice)
                    _minAskPrice = priceIdx;  // this level becomes new best
            }
        }
    }

    void popFront(PriceLevel& priceLevel, size_t priceIdx, OrderSide side)
    {
        auto node = priceLevel.head;
        if (!node) return;

        priceLevel.head = node->next;
        if (priceLevel.head)
            priceLevel.head->prev = nullptr;
        else
            priceLevel.tail = nullptr;

        // if level became empty, update best price trackers via O(1) cached next-level jump
        if (!priceLevel.head)
        {
            if (side == OrderSide::Sell && priceIdx == _minAskPrice)
            {
                // O(1) jump to next non-empty ask level instead of linear scan
                _minAskPrice = _asks[priceIdx].nextNonEmpty;
            }
            else if (side == OrderSide::Buy && priceIdx == _maxBidPrice)
            {
                // O(1) jump to previous non-empty bid level instead of linear scan
                _maxBidPrice = _bids[priceIdx].nextNonEmpty;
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