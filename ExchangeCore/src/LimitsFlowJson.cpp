#include "LimitsFlowJson.h"

#include <httplib.h>
#include <nlohmann/json.hpp>

struct JsonCmdServer::Impl
{
    std::function<double()> priceGetter;
	httplib::Server server;
};

JsonCmdServer::JsonCmdServer()
	: _pImpl(std::make_unique<Impl>())
{
}

void JsonCmdServer::setPriceGetter(std::function<double()> priceGetter)
{
    _pImpl->priceGetter = std::move(priceGetter);
};

void JsonCmdServer::start()
{

	_pImpl->server.Get("/ticker/price",
        [this](const httplib::Request& req, httplib::Response& res)
        {
            nlohmann::json response;

            if (req.has_param("symbol"))
            {
                std::string symbol = req.get_param_value("symbol");

                response = {
                    {"symbol", symbol},
                    {"price", _pImpl->priceGetter()}
                };
            }

            res.set_content(response.dump(), "application/json");
        });

    _pImpl->server.listen("0.0.0.0", 33912);
}

JsonCmdServer::~JsonCmdServer() = default;
