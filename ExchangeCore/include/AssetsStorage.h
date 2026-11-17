#pragma once

#include "Asset.h"

#include <map>
#include <string>
#include <string_view>

// All assets known to the exchange. Filled once at startup and read-only afterwards.
class AssetsStorage
{
public:
    // returns false if the asset is invalid or its id or name is already used
    bool addAsset(Asset asset);

    const Asset* findAsset(std::string_view name) const;
    const Asset* findAsset(uint32_t id) const;

private:
    // Not used on the hot path, so a std::map is fine.
    // std::map never moves its elements, so returned pointers stay valid while assets are added
    std::map<std::string, Asset, std::less<>> _assets;
};
