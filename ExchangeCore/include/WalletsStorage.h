#pragma once

#include "Wallet.h"

#include <map>
#include <mutex>
#include <optional>

// All wallets of the exchange.
// Thread safe: a wallet can be used by several tickers (USD by BTCUSD and ESUSD), and every ticker
// runs on its own thread.
class WalletsStorage
{
public:
    // returns false if the wallet is invalid or its id is already used
    bool addWallet(const Wallet& wallet);

    // returns a copy: the wallet can be changed by other threads right after this call
    std::optional<Wallet> findWallet(uint64_t id) const;

    // moves amount from available to locked. Returns false if there is not enough available
    bool lock(uint64_t id, int64_t amount);

    // moves the whole available balance to locked and returns the moved amount
    int64_t lockAllAvailable(uint64_t id);

    // moves amount from locked back to available
    void unlock(uint64_t id, int64_t amount);

    // The exchange of one trade: base goes from seller to buyer, quote goes from buyer to seller.
    // Takes the amounts from locked balances and adds them to available balances.
    // All or nothing: returns false and changes nothing if the locked balances are not enough.
    bool settle(uint64_t sellerBaseWalletId, uint64_t buyerBaseWalletId, int64_t baseAmount,
        uint64_t buyerQuoteWalletId, uint64_t sellerQuoteWalletId, int64_t quoteAmount);

private:
    // one mutex for all wallets is the simplest correct option, but it is shared by all ticker threads
    mutable std::mutex _mutex;
    std::map<uint64_t, Wallet> _wallets;
};
