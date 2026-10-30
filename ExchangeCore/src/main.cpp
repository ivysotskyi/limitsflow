#include "OrdersMatcher.h"
#include "GatewayREST.h"
#include "GatewayFIX.h"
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
    GatewayREST fix(tickers);

    std::jthread restThread([&rest](std::stop_token stopToken) {
        rest.start(33912);
        });

    std::jthread fixThread([&fix](std::stop_token stopToken) {
        fix.start(5001);
        });

    restThread.join();
    fixThread.join();

    return 0;
}