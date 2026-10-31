#pragma once

#include "ITickersStorage.h"

#include <memory>
#include <string>

class GatewayFIX
{
public:
    GatewayFIX(ITickersStorage& tickersStorage, std::string fixConfigFile);
    ~GatewayFIX();

    GatewayFIX(const GatewayFIX&) = delete;
    GatewayFIX& operator=(const GatewayFIX&) = delete;

    void start();
    void stop();

private:
    class Impl;
    std::unique_ptr<Impl> _impl;
};