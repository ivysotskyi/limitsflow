#include "OrdersMatcher.h"
#include "GatewayREST.h"
#include "TickerContext.h"
#include "TickersStorage.h"

#include <thread>

int main()
{
    TickersStorage tickers;

    tickers.addTicker("BTC", TickerContext{ 10, 1000 });
    tickers.addTicker("ES", TickerContext{ 4, 1 }); //real futures ticks for ES (SPX) is 0.25 dollars
    tickers.addTicker("EUR", TickerContext{ 100000, 1 });

    GatewayREST rest(tickers);
    rest.start(33912);
    return 0;
}