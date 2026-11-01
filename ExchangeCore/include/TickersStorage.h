#pragma once

#include "TickerContext.h"
#include "ITickersStorage.h"

#include <map>

class TickersStorage : public ITickersStorage
{
public:
    void addTicker(std::string ticker, TickerContext&& context);

    TickerContext* findTicker(std::string_view symbolName) override;
    void startAll() override;
    void stopAll() override;

private:
    std::map<std::string, TickerContext, std::less<>> _tickers;
};