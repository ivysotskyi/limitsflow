#include "LimitsFlowJson.h"
#include "TickerContext.h"
#include "TickerEngine.h"

#include <httplib.h>
#include <nlohmann/json.hpp>

struct JsonCmdServer::Impl
{
    Impl()
    {
        tickers.emplace("BTC", TickerContext{10, 1000});
        tickers.emplace("ES", TickerContext{4, 1}); //real futures ticks for ES (SPX) is 0.25 dollars
        tickers.emplace("EUR", TickerContext{100000, 1});

        for (auto& ticker : tickers) {
            ticker.second.tickerEngine->start();
        }
    }

    ~Impl()
    {
        for (auto& ticker : tickers) {
            ticker.second.tickerEngine->stop();
        }
    }

	httplib::Server server;
    std::map<std::string, TickerContext> tickers;
};

JsonCmdServer::JsonCmdServer()
	: _pImpl(std::make_unique<Impl>())
{
}

void JsonCmdServer::start(int port)
{
	_pImpl->server.Get("/ticker/price",
        [this](const httplib::Request& req, httplib::Response& res)
        {
            nlohmann::json response;

            if (req.has_param("symbol"))
            {
                std::string symbol = req.get_param_value("symbol");

                if (_pImpl->tickers.count(symbol) == 0)
                {
                    response = {
                        {"symbol", symbol},
                        {"error", "symbol not found"}
                    };
                } else
                {
                    response = {
                        {"symbol", symbol},
                        {"price", _pImpl->tickers[symbol].tickerEngine->readState() * _pImpl->tickers[symbol].getTickSize()}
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

				auto itFoundTicker = _pImpl->tickers.find(symbol);

                if (itFoundTicker == _pImpl->tickers.end())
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

                    const double tickSize = itFoundTicker->second.getTickSize();
                    const double lotStep = itFoundTicker->second.getLotStep();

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
            static int orderId = 0;
            Order order;
            order.id = orderId++;

            nlohmann::json response;

            std::string priceInput;
            std::string quantityInput;

            std::string symbol;
            if (req.has_param("symbol"))
            {
                symbol = req.get_param_value("symbol");
            }
            if (req.has_param("side"))
            {
                std::string side = req.get_param_value("side");
                if (side == "buy")
                {
                    order.side = OrderSide::Buy;
                } else if (side == "sell")
                {
                    order.side = OrderSide::Sell;
                }
            }
            if (req.has_param("type"))
            {
                std::string type = req.get_param_value("type");
                if (type == "limit")
                {
                    order.type = OrderType::Limit; 
                } else if (type == "market")
                {
                    order.type = OrderType::Market;
                }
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
                auto itFoundTicker = _pImpl->tickers.find(symbol);

                if (itFoundTicker == _pImpl->tickers.end())
                {
                    response = {
                        {"symbol", symbol},
                        {"error", "symbol not found"}
                    };
                }
                else
                {
                    if (order.type == OrderType::Limit &&
                        !TickerContext::convertStrFloatNumToScaledInt(order.price, priceInput, itFoundTicker->second.priceScale))
                    {
                        response = {
                            {"symbol", symbol},
                            {"error", "invalid price format"}
                        };
                        res.set_content(response.dump(), "application/json");
                        return;
                    }
                    if (!TickerContext::convertStrFloatNumToScaledInt(order.quantity, quantityInput, itFoundTicker->second.quantityScale))
                    {
                        response = {
                            {"symbol", symbol},
                            {"error", "invalid quantity format"}
                        };
                        res.set_content(response.dump(), "application/json");
                        return;
                    }
                    else if (order.quantity <= 0)
                    {
                        response = {
                            {"symbol", symbol},
                            {"warning", "empty order"}
                        };
                    }

                    // TODO: validate price and quantity with tick size and lot step of this symbol

                    //need to move to '<<' operator of 'Trade'
                    std::cout << "server accepted order"
                        << "orderId=" << order.id
                        << " side=" << (order.side == OrderSide::Buy ? "buy" : "sell")
                        << " type=" << (order.type == OrderType::Market ? "market" : "limit")
                        << " price=" << order.price
                        << " quantity=" << order.quantity
                        << std::endl;
                    //here we push (copy) an order into a ring internal memory, that's why
                    //we don't care that stack order object is destroyed once we out of this lambda
                    _pImpl->tickers[symbol].tickerEngine->getRing().push(order);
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

JsonCmdServer::~JsonCmdServer() = default;
