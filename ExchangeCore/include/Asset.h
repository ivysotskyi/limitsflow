#pragma once

#include <cstdint>
#include <string>

// An asset is something can be held in a wallet: a currency (USD, EUR) or an instrument (BTC, ES).
// A trading pair (ticker) exchanges a base asset for a quote asset: buying BTCUSD gives BTC (base)
// and pays USD (quote).
// With scale 100000000 (1e8), 1.5 BTC is stored as 150000000. Never use double for money.
struct Asset
{
    // 0 is reserved as "no asset"
    uint32_t id = 0;
    std::string name;
    // 1 / smallest representable amount of the asset
    int64_t scale = 1;
};
