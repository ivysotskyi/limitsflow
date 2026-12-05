#include "GatewayREST.h"
#include "TickerContext.h"
#include "TickerEngine.h"
#include "TickersStorage.h"
#include "IDGenerator.h"
#include "ProducerSlotAllocator.h"

#include <optional>

#include <httplib.h>
#include <nlohmann/json.hpp>

namespace
{
    // Fixed number of HTTP worker threads. A fixed size (min == max) means no threads
    // are created later, so each one can claim its producer slot once and keep it.
    constexpr size_t kRestWorkerThreads = 4;

    // Parse the "side" and "type" query parameters of an order request.
    // Returns nullopt for anything unknown, so the caller can reject the request.
    // A missing or unknown value must never fall back to a default (Buy / Limit),
    // because that would send an order the client did not ask for.
    std::optional<OrderSide> parseOrderSide(std::string_view side)
    {
        if (side == "buy")
        {
            return OrderSide::Buy;
        }
        if (side == "sell")
        {
            return OrderSide::Sell;
        }
        return std::nullopt;
    }

    std::optional<OrderType> parseOrderType(std::string_view type)
    {
        if (type == "limit")
        {
            return OrderType::Limit;
        }
        if (type == "market")
        {
            return OrderType::Market;
        }
        return std::nullopt;
    }
}

struct GatewayREST::Impl
{
    Impl(TickersStorage& tickersStorage, IDGenerator& ids, ProducerSlotAllocator& slots)
        : tickers(tickersStorage)
        , orderIds(ids)
        , producerSlots(slots)
    {
    }

    ~Impl()
    {
    }

	httplib::Server server;
    TickersStorage& tickers;
    IDGenerator& orderIds;
    ProducerSlotAllocator& producerSlots;
};

GatewayREST::GatewayREST(TickersStorage& tickersStorage, IDGenerator& orderIds, ProducerSlotAllocator& producerSlots)
	: _pImpl(std::make_unique<Impl>(tickersStorage, orderIds, producerSlots))
{
}

void GatewayREST::start(int port)
{
	// httplib calls this factory once, when the server starts listening, and takes
	// ownership of the TaskQueue it returns. The default queue is dynamic: it creates
	// extra threads under load and lets them exit later. Here base == max, so the
	// pool has exactly kRestWorkerThreads threads for its whole lifetime. That is what
	// lets each thread claim a producer slot once and keep it.
	// Must be set before server.listen() (called from this function's caller).
	_pImpl->server.new_task_queue = []
	{
		return new httplib::ThreadPool(kRestWorkerThreads, kRestWorkerThreads);
	};

	_pImpl->server.Get("/ticker/price",
        [this](const httplib::Request& req, httplib::Response& res)
        {
            nlohmann::json response;

            if (req.has_param("symbol"))
            {
                std::string symbol = req.get_param_value("symbol");

                TickerContext* ticker = _pImpl->tickers.findTicker(symbol);

                if (!ticker)
                {
                    response = {
                        {"symbol", symbol},
                        {"error", "symbol not found"}
                    };
                } else
                {
                    response = {
                        {"symbol", symbol},
                        {"price", ticker->tickerEngine->readState() * ticker->getTickSize()}
                    };
                }
            }

            res.set_content(response.dump(), "application/json");
        });

    _pImpl->server.Get("/ticker/exchangeInfo",
        [this](const httplib::Request& req, httplib::Response& res)
        {
            nlohmann::json response;

            if (req.has_param("symbol"))
            {
                std::string symbol = req.get_param_value("symbol");

                TickerContext* ticker = _pImpl->tickers.findTicker(symbol);

                if (!ticker)
                {
                    response = {
                        {"symbol", symbol},
                        {"error", "symbol not found"}
                    };
                } else
                {
                    response["symbols"] = nlohmann::json::array();
                    nlohmann::json symbolJson;
                    symbolJson["symbol"] = symbol;

                    const double tickSize = ticker->getTickSize();
                    const double lotStep = ticker->getLotStep();

                    // orderTypes
                    symbolJson["orderTypes"] = {
                        "limit", "market"
                    };

                    // filters
                    symbolJson["filters"] = nlohmann::json::array({
                        {
                            {"filterType", "PRICE_FILTER"},
                            {"minPrice", tickSize},
                            {"tickSize", tickSize}
                        },
                        {
                            {"filterType", "LOT_SIZE"},
                            {"minQty", lotStep},
                            {"stepSize", lotStep}
                        }
                        });

                    response["symbols"].push_back(symbolJson);
                }
            }

            res.set_content(response.dump(), "application/json");
        });


    _pImpl->server.Get("/order",
        [this](const httplib::Request& req, httplib::Response& res)
        {
            Order order;

            nlohmann::json response;

            std::string priceInput;
            std::string quantityInput;

            std::string symbol;
            if (req.has_param("symbol"))
            {
                symbol = req.get_param_value("symbol");
            }

            // a missing or unknown side/type stays nullopt and is rejected below;
            // it must not fall back to a default (that would place an order the client didn't ask for)
            std::optional<OrderSide> side;
            if (req.has_param("side"))
            {
                side = parseOrderSide(req.get_param_value("side"));
            }
            std::optional<OrderType> type;
            if (req.has_param("type"))
            {
                type = parseOrderType(req.get_param_value("type"));
            }
            if (req.has_param("timeInForce"))
            {
            }
            if (req.has_param("quantity"))
            {
                quantityInput = req.get_param_value("quantity");
            }
            if (req.has_param("price"))
            {
                priceInput = req.get_param_value("price");
            }
            if (req.has_param("timestamp"))
            {
            }
            if (req.has_param("signature"))
            {
            }

            if (symbol.empty())
            {
                response = {
                        {"error", "no symbol provided"}
                    };
            }
            else
            {
                TickerContext* ticker = _pImpl->tickers.findTicker(symbol);

                if (!ticker)
                {
                    response = {
                        {"symbol", symbol},
                        {"error", "symbol not found"}
                    };
                }
                else
                {
                    if (!side)
                    {
                        response = {
                            {"symbol", symbol},
                            {"error", "invalid side"}
                        };
                        res.set_content(response.dump(), "application/json");
                        return;
                    }
                    if (!type)
                    {
                        response = {
                            {"symbol", symbol},
                            {"error", "invalid type"}
                        };
                        res.set_content(response.dump(), "application/json");
                        return;
                    }
                    order.side = *side;
                    order.type = *type;

                    if (order.type == OrderType::Limit &&
                        !TickerContext::convertStrFloatNumToScaledInt(order.price, priceInput, ticker->priceScale))
                    {
                        response = {
                            {"symbol", symbol},
                            {"error", "invalid price format"}
                        };
                        res.set_content(response.dump(), "application/json");
                        return;
                    }
                    if (!TickerContext::convertStrFloatNumToScaledInt(order.quantity, quantityInput, ticker->quantityScale))
                    {
                        response = {
                            {"symbol", symbol},
                            {"error", "invalid quantity format"}
                        };
                        res.set_content(response.dump(), "application/json");
                        return;
                    }
                    // zero quantity is rejected here, before any ID is taken or any order is queued
                    if (order.quantity <= 0)
                    {
                        response = {
                            {"symbol", symbol},
                            {"error", "quantity must be greater than zero"}
                        };
                        res.set_content(response.dump(), "application/json");
                        return;
                    }

                    // TODO: validate price and quantity with tick size and lot step of this symbol

                    // ID is taken only after validation, so rejected requests don't consume one
                    order.id = _pImpl->orderIds.next();

                    //here we push (copy) an order into a ring internal memory, that's why
                    //we don't care that stack order object is destroyed once we out of this lambda
                    // each HTTP worker thread submits through its own slot (its own ring),
                    // so each ring has exactly one producer
                    uint32_t slot = 0;
                    if (!ProducerSlotAllocator::currentThreadSlot(_pImpl->producerSlots, slot)
                        || !ticker->tickerEngine->submit(slot, order))
                    {
                        response = {
                            { "symbol", symbol },
                            { "error", "system overloaded" }
                        };
                    }
                    else
                    {
                        // log only orders that were actually queued
                        std::cout << "server accepted order"
                            << "orderId=" << order.id
                            << " side=" << (order.side == OrderSide::Buy ? "buy" : "sell")
                            << " type=" << (order.type == OrderType::Market ? "market" : "limit")
                            << " price=" << order.price
                            << " quantity=" << order.quantity
                            << std::endl;
                    }
                }
            }

            if (response.empty())
            {
                response = {
                    {"message", "order accepted"}
                };
            }

            res.set_content(response.dump(), "application/json");
        });

    _pImpl->server.listen("0.0.0.0", port);
}

void GatewayREST::stop()
{
    _pImpl->server.stop();
}

GatewayREST::~GatewayREST()
{
    stop();
}
