#include "AssetsStorage.h"
#include "OrdersMatcher.h"
#include "GatewayREST.h"
#include "GatewayFIX.h"
#include "TickerContext.h"
#include "TickerEngine.h"
#include "TickersStorage.h"
#include "WalletsStorage.h"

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

    // demo balances, until there is a way to create and fund wallets
    WalletsStorage wallets;

    bool walletsOk = true;
    walletsOk &= wallets.addWallet({ 1, usd.id, 100000000000 });
    walletsOk &= wallets.addWallet({ 2, btc.id, 100000000000000 });
    walletsOk &= wallets.addWallet({ 3, es.id, 1000000 });
    walletsOk &= wallets.addWallet({ 4, eur.id, 100000000000 });
    if (!walletsOk)
    {
        std::cerr << "Failed to configure wallets" << std::endl;
        return 1;
    }

    TickersStorage tickers;

    auto addTicker = [&](const char* name, const Asset& base, const Asset& quote, int64_t priceScale, int64_t quantityScale)
    {
        TickerContext context{ base.id, quote.id, priceScale, quantityScale };
        context.tickerEngine->useWallets({ &wallets, base.id, quote.id, base.scale, quote.scale, priceScale, quantityScale });
        tickers.addTicker(name, std::move(context));
    };

    addTicker("BTCUSD", btc, usd, 10, 1000);
    addTicker("ESUSD", es, usd, 4, 1); //real futures ticks for ES (SPX) is 0.25 dollars
    addTicker("EURUSD", eur, usd, 100000, 1);

    tickers.startAll();

    GatewayFIX fix(tickers, fixConfigFile);
    fix.start(); // async (returns control to this thread)

    GatewayREST rest(tickers);
    rest.start(33912); // synchronous (blocks thread)

    tickers.stopAll();

    return 0;
}
