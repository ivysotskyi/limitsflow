#include "models/CandleChartDataModel.h"

#include <Qt>

QVariantMap CandleChartDataModel::CandlestickData::toQVariantMap() const
{
    return QVariantMap{{
        {"timestamp", timestamp},
        {"open", open},
        {"high", high},
        {"low", low},
        {"close", close},
    }};
}

CandleChartDataModel::CandleChartDataModel(QObject* parent)
    : QObject(parent)
    , _minPrice(std::numeric_limits<double>::max())
    , _maxPrice(std::numeric_limits<double>::min())
{
}

void CandleChartDataModel::addCandle(int64_t timestamp, double open, double high, double low, double close)
{
    _candles.append({ timestamp, open, high, low, close });

    const bool minPriceChange = updateMinPrice(low);
    const bool maxPriceChange = updateMaxPrice(high);

    emit countChanged();
    emit candleChanged(_candles.size() - 1);

    if (minPriceChange)
        emit minPriceChanged();

    if (maxPriceChange)
        emit maxPriceChanged();
}

int CandleChartDataModel::candlesCount() const
{
    return static_cast<int>(_candles.size());
}

double CandleChartDataModel::getMinPrice() const
{
    return _minPrice;
}

double CandleChartDataModel::getMaxPrice() const
{
    return _maxPrice;
}

bool CandleChartDataModel::updateMinPrice(double newValue)
{
    if (newValue >= _minPrice)
        return false;

    _minPrice = newValue;

    return true;
}

bool CandleChartDataModel::updateMaxPrice(double newValue)
{
    if (newValue <= _maxPrice)
        return false;

    _maxPrice = newValue;

    return true;
}

QVariantMap CandleChartDataModel::getCandle(int index) const
{
    if (index < 0 || index >= _candles.size())
        return QVariantMap{};

    return _candles[index].toQVariantMap();
}
