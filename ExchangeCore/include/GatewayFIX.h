#pragma once

#include <memory>
#include <string>

class TickersStorage;

class GatewayFIX
{
public:
    GatewayFIX(TickersStorage& tickersStorage, std::string fixConfigFile);
    ~GatewayFIX();

    GatewayFIX(const GatewayFIX&) = delete;
    GatewayFIX& operator=(const GatewayFIX&) = delete;

    void start();
    void stop();

private:
    class Impl;
    std::unique_ptr<Impl> _impl;
};