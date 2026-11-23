#include "OrdersMatcher.h"
#include "GatewayREST.h"
#include "GatewayFIX.h"
#include "TickerContext.h"
#include "TickersStorage.h"
#include "IDGenerator.h"

#include <thread>

#include <exception>
#include <iostream>

int main()
{
    // Starting ID for order numbering. Hard-coded for now; later it will be
    // read from the backup file or database so IDs continue after a restart.
    IDGenerator orderIds(1);

    TickersStorage tickers;

    tickers.addTicker("BTC", TickerContext{ 10, 1000 });
    tickers.addTicker("ES", TickerContext{ 4, 1 }); //real futures ticks for ES (SPX) is 0.25 dollars
    tickers.addTicker("EUR", TickerContext{ 100000, 1 });

    tickers.startAll();

    GatewayFIX fix(tickers, orderIds, "config/fix/acceptor.ini");
    fix.start(); // async (returns control to this thread)

    GatewayREST rest(tickers, orderIds);
    rest.start(33912); // synchronous (blocks thread)

    tickers.stopAll();

    return 0;
}