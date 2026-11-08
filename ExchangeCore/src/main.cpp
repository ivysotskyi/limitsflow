#include "OrdersMatcher.h"
#include "GatewayREST.h"
#include "GatewayFIX.h"
#include "TickerContext.h"
#include "TickersStorage.h"

#include <thread>

#include <exception>
#include <iostream>

const char* const fixConfigFile = "config/fix/acceptor.ini";
int main()
{
    TickersStorage tickers;

    tickers.addTicker("BTCUSD", TickerContext{ 10, 1000 });
    tickers.addTicker("ESUSD", TickerContext{ 4, 1 }); //real futures ticks for ES (SPX) is 0.25 dollars
    tickers.addTicker("EURUSD", TickerContext{ 100000, 1 });

    tickers.startAll();

    GatewayFIX fix(tickers, fixConfigFile);
    fix.start(); // async (returns control to this thread)

    GatewayREST rest(tickers);
    rest.start(33912); // synchronous (blocks thread)

    tickers.stopAll();

    return 0;
}
