#include "WalletsStorage.h"

bool WalletsStorage::addWallet(const Wallet& wallet)
{
    if (wallet.id == 0 || wallet.assetId == 0 || wallet.available < 0 || wallet.locked < 0)
        return false;

    std::lock_guard guard(_mutex);
    return _wallets.emplace(wallet.id, wallet).second;
}

std::optional <Wallet> WalletsStorage::findWallet(uint64_t id) const
{
    std::lock_guard guard(_mutex);

    auto it = _wallets.find(id);

    if (it == _wallets.end())
        return std::nullopt;

    return it->second;
}

bool WalletsStorage::lock(uint64_t id, int64_t amount)
{
    std::lock_guard guard(_mutex);

    auto it = _wallets.find(id);

    if (it == _wallets.end() || amount < 0 || it->second.available < amount)
        return false;

    it->second.available -= amount;
    it->second.locked += amount;
    return true;
}

int64_t WalletsStorage::lockAllAvailable(uint64_t id)
{
    std::lock_guard guard(_mutex);

    auto it = _wallets.find(id);

    if (it == _wallets.end())
        return 0;

    const int64_t amount = it->second.available;
    it->second.available = 0;
    it->second.locked += amount;
    return amount;
}

void WalletsStorage::unlock(uint64_t id, int64_t amount)
{
    std::lock_guard guard(_mutex);

    auto it = _wallets.find(id);

    if (it == _wallets.end())
        return;

    it->second.locked -= amount;
    it->second.available += amount;
}

bool WalletsStorage::settle(uint64_t sellerBaseWalletId, uint64_t buyerBaseWalletId, int64_t baseAmount,
    uint64_t buyerQuoteWalletId, uint64_t sellerQuoteWalletId, int64_t quoteAmount)
{
    std::lock_guard guard(_mutex);

    auto sellerBase = _wallets.find(sellerBaseWalletId);
    auto buyerBase = _wallets.find(buyerBaseWalletId);
    auto buyerQuote = _wallets.find(buyerQuoteWalletId);
    auto sellerQuote = _wallets.find(sellerQuoteWalletId);

    if (sellerBase == _wallets.end() || buyerBase == _wallets.end() ||
        buyerQuote == _wallets.end() || sellerQuote == _wallets.end())
        return false;

    if (sellerBase->second.locked < baseAmount || buyerQuote->second.locked < quoteAmount)
        return false;

    sellerBase->second.locked -= baseAmount;
    buyerBase->second.available += baseAmount;

    buyerQuote->second.locked -= quoteAmount;
    sellerQuote->second.available += quoteAmount;

    return true;
}
