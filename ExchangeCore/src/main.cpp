#include "AssetsStorage.h"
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
    AssetsStorage assets;

    bool assetsOk = true;
    assetsOk &= assets.addAsset({ 1, "USD", 100 });        // cents
    assetsOk &= assets.addAsset({ 2, "EUR", 100 });        // cents
    assetsOk &= assets.addAsset({ 3, "BTC", 100000000 });  // satoshi
    assetsOk &= assets.addAsset({ 4, "ES", 1 });           // whole futures contracts
    if (!assetsOk)
    {
        std::cerr << "Failed to configure assets" << std::endl;
        return 1;
    }

    const Asset& usd = *assets.findAsset("USD");
    const Asset& eur = *assets.findAsset("EUR");
    const Asset& btc = *assets.findAsset("BTC");
    const Asset& es = *assets.findAsset("ES");

    TickersStorage tickers;

    tickers.addTicker("BTCUSD", TickerContext{ btc.id, usd.id, 10, 1000 });
    tickers.addTicker("ESUSD", TickerContext{ es.id, usd.id, 4, 1 }); //real futures ticks for ES (SPX) is 0.25 dollars
    tickers.addTicker("EURUSD", TickerContext{ eur.id, usd.id, 100000, 1 });

    tickers.startAll();

    GatewayFIX fix(tickers, fixConfigFile);
    fix.start(); // async (returns control to this thread)

    GatewayREST rest(tickers);
    rest.start(33912); // synchronous (blocks thread)

    tickers.stopAll();

    return 0;
}
