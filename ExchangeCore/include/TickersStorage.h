#pragma once

#include "TickerContext.h"

#include <map>

class TickersStorage
{
public:
    void addTicker(std::string ticker, TickerContext&& context);

    TickerContext* findTicker(std::string_view symbolName);
    void startAll();
    void stopAll();

private:
    std::map<std::string, TickerContext, std::less<>> _tickers;
};