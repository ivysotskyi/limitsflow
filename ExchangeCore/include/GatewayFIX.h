#pragma once

#include "ITickersStorage.h"

#include <memory>

class GatewayFIX
{
public:
    GatewayFIX(ITickersStorage& tickersStorage);
    ~GatewayFIX();

    GatewayFIX(const GatewayFIX&) = delete;
    GatewayFIX& operator=(const GatewayFIX&) = delete;

    void start(int port);
    void stop();

private:
    class Impl;
    std::unique_ptr<Impl> _impl;
};