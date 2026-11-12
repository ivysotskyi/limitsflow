#include "models/CandleChartDataModel.h"

#include <Qt>
#include <QDateTime>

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

void CandleChartDataModel::updateLastPrice(double price)
{
    const int64_t currCandleTime = QDateTime::currentSecsSinceEpoch() / 60;
    const bool emptyChart = _candles.isEmpty();
    if(emptyChart || _candles.last().timestamp != currCandleTime)
    {
        addCandle(currCandleTime,price,price,price,price);
        return;
    }

    CandlestickData& lastCandle = _candles.last();
    lastCandle.close = price;
    lastCandle.high = std::max(lastCandle.high, price);
    lastCandle.low = std::min(lastCandle.low, price);

    // Emit the NOTIFY signals like addCandle does, so any QML binding on
    // minPrice/maxPrice re-evaluates (not only the repaint triggered by candleChanged).
    const bool minPriceChange = updateMinPrice(price);
    const bool maxPriceChange = updateMaxPrice(price);

    emit candleChanged(_candles.count() - 1);

    if (minPriceChange)
        emit minPriceChanged();

    if (maxPriceChange)
        emit maxPriceChanged();
}

const QVector<CandleChartDataModel::CandlestickData>& CandleChartDataModel::candles() const
{
    return _candles;
}

QVariantMap CandleChartDataModel::getCandle(int index) const
{
    if (index < 0 || index >= _candles.size())
        return QVariantMap{};

    return _candles[index].toQVariantMap();
}
