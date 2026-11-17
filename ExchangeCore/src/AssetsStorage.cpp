#include "AssetsStorage.h"

bool AssetsStorage::addAsset(Asset asset)
{
    if (asset.id == 0 || asset.name.empty() || asset.scale <= 0)
        return false;

    if (findAsset(asset.id) || findAsset(asset.name))
        return false;

    std::string name = asset.name;
    _assets.emplace(std::move(name), std::move(asset));
    return true;
}

const Asset* AssetsStorage::findAsset(std::string_view name) const
{
    auto it = _assets.find(name);

    if (it == _assets.end())
        return nullptr;

    return &(it->second);
}

const Asset* AssetsStorage::findAsset(uint32_t id) const
{
    // linear search: an exchange - not called per order
    for (const auto& [_, asset] : _assets)
    {
        if (asset.id == id)
            return &asset;
    }

    return nullptr;
}
