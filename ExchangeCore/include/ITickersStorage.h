#pragma once

#include <string_view>

class TickerContext;

class ITickersStorage
{
public:
    virtual TickerContext* findTicker(std::string_view symbolName) = 0;
    virtual void startAll() = 0;
    virtual void stopAll() = 0;
    virtual ~ITickersStorage() = default;
};