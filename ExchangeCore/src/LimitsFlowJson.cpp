#include "LimitsFlowJson.h"
#include "TickerEngine.h"

#include <httplib.h>
#include <nlohmann/json.hpp>

struct Instrument
{
    std::unique_ptr<TickerEngine> tickerEngine;
    //priceScale = 1/tick_size. If price tick size is 0.1 USD - then priceScale is 10
    int64_t priceScale = 1;
    //quantityScale = 1/lot_step. If lot step is 0.001 of instrument - then quantityScale is 1000
    int64_t quantityScale = 1;
};

struct JsonCmdServer::Impl
{
    Impl()
    {
        //unique_ptr, because internal atomics are non-copiable, non-movable
        tickers.emplace("BTC", std::make_unique<TickerEngine>());
        tickers.emplace("ES", std::make_unique<TickerEngine>());
        tickers.emplace("EUR", std::make_unique<TickerEngine>());

        tickers["BTC"].priceScale = 10;
        //real futures ticks for ES (SPX) is 0.25 dollars
        tickers["ES"].priceScale = 4;
        tickers["EUR"].priceScale = 100000;

        tickers["BTC"].quantityScale = 1000;
        tickers["ES"].quantityScale = 1;
        tickers["EUR"].quantityScale = 1;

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
    std::map<std::string, Instrument> tickers;
};

JsonCmdServer::JsonCmdServer()
	: _pImpl(std::make_unique<Impl>())
{
}

void JsonCmdServer::start()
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
                        {"price", _pImpl->tickers[symbol].tickerEngine->readState()}
                    };
                }
            }

            res.set_content(response.dump(), "application/json");
        });

    _pImpl->server.Get("/ticker/price_scale",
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
                        {"price_scale", _pImpl->tickers[symbol].priceScale}
                    };
                }
            }

            res.set_content(response.dump(), "application/json");
        });

    _pImpl->server.Get("/ticker/quantity_scale",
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
                        {"quantity_scale", _pImpl->tickers[symbol].quantityScale}
                    };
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
                order.quantity = std::stoll(req.get_param_value("quantity"));
            }
            if (req.has_param("price"))
            {
                order.price = std::stoll(req.get_param_value("price"));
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
            } else if (_pImpl->tickers.count(symbol) == 0)
            {
                    response = {
                        {"symbol", symbol},
                        {"error", "symbol not found"}
                    };
            } else if (order.quantity != 0)
            {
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
            } else
            {
                response = {
                    {"symbol", symbol},
                    {"warning", "empty order"}
                };
            }

            if (response.empty())
            {
                response = {
                    {"message", "order accepted"}
                };
            }

            res.set_content(response.dump(), "application/json");
        });

    _pImpl->server.listen("0.0.0.0", 33912);
}

JsonCmdServer::~JsonCmdServer() = default;
