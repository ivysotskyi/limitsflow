#pragma once

#include <memory>
#include <string>

class TickersStorage;
class IDGenerator;

class GatewayFIX
{
public:
    // orderIds is owned by the caller (main) and must outlive this gateway.
    GatewayFIX(TickersStorage& tickersStorage, IDGenerator& orderIds, std::string fixConfigFile);
    ~GatewayFIX();

    GatewayFIX(const GatewayFIX&) = delete;
    GatewayFIX& operator=(const GatewayFIX&) = delete;

    void start();
    void stop();

private:
    class Impl;
    std::unique_ptr<Impl> _impl;
};