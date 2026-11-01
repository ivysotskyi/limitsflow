#include "TickersStorage.h"
#include "TickerEngine.h"

void TickersStorage::addTicker(std::string ticker, TickerContext&& context)
{
    _tickers.emplace(
        std::move(ticker),
        std::move(context)
    );
}

TickerContext* TickersStorage::findTicker(std::string_view symbolName)
{
    auto it = _tickers.find(symbolName);

    if (it == _tickers.end())
        return nullptr;

    return &(it->second);
}

void TickersStorage::startAll()
{
    for (auto& [_,ticker] : _tickers) {
        ticker.tickerEngine->start();
    }
}

void TickersStorage::stopAll()
{
    for (auto& [_,ticker] : _tickers) {
        ticker.tickerEngine->stop();
    }
}
