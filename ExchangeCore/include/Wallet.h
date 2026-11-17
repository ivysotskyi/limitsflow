#pragma once

#include <cstdint>

// A wallet holds a balance of exactly one asset, in the asset's smallest units (see Asset::scale).
// An order uses a pair of wallets: one for the base asset and one for the quote asset of its ticker.
struct Wallet
{
    uint64_t id = 0; // 0 is reserved as "no wallet"
    uint32_t assetId = 0;
    int64_t available = 0; // free to be used by new orders
    int64_t locked = 0; // reserved by open orders
};
