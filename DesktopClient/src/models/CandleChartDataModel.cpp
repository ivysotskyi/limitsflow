#include "models/CandleChartDataModel.h"

#include <Qt>
#include <QDateTime>

#include <algorithm>
#include <array>
#include <limits>

namespace
{
struct Timeframe
{
    int seconds;
    const char* label;
};

// The only place that lists the timeframes. Each is a whole multiple of the smaller ones,
// so candle boundaries of different timeframes line up.
constexpr std::array<Timeframe, 6> supportedTimeframes{{
    {5, "5s"},
    {60, "1m"},
    {5 * 60, "5m"},
    {15 * 60, "15m"},
    {60 * 60, "1h"},
    {4 * 60 * 60, "4h"},
}};
} // namespace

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

int CandleChartDataModel::getTimeframeSec() const
{
    return _timeframeSec;
}

void CandleChartDataModel::setTimeframeSec(int timeframeSec)
{
    if (timeframeSec == _timeframeSec)
        return;

    const bool supported = std::any_of(supportedTimeframes.begin(), supportedTimeframes.end(),
                                       [timeframeSec](const Timeframe& tf) { return tf.seconds == timeframeSec; });
    if (!supported)
        return;

    _timeframeSec = timeframeSec;
    // The current candles were built for the old timeframe. Until the server provides
    // history, the new timeframe starts empty and fills from live prices.
    resetCandles();
    emit timeframeSecChanged();
}

QVariantList CandleChartDataModel::getSupportedTimeframes() const
{
    QVariantList list;
    for (const Timeframe& tf : supportedTimeframes)
        list.append(QVariantMap{{"seconds", tf.seconds}, {"label", QString::fromLatin1(tf.label)}});
    return list;
}

QString CandleChartDataModel::getSymbol() const
{
    return _symbol;
}

void CandleChartDataModel::setSymbol(const QString& symbol)
{
    if (symbol == _symbol)
        return;

    _symbol = symbol;
    resetCandles();
    emit symbolChanged();
}

void CandleChartDataModel::resetCandles(const QVector<CandlestickData>& candles)
{
    _candles = candles;

    // Recompute the all-time range from scratch: the old candles are gone.
    _minPrice = std::numeric_limits<double>::max();
    _maxPrice = std::numeric_limits<double>::min();
    for (const CandlestickData& candle : _candles)
    {
        updateMinPrice(candle.low);
        updateMaxPrice(candle.high);
    }

    emit countChanged();
    emit minPriceChanged();
    emit maxPriceChanged();
    emit candlesReset();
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
    // Candle periods are aligned to the Unix epoch (UTC), like on exchanges: a 4h candle
    // always covers 00-04, 04-08, ... UTC, no matter when the app started. The timestamp
    // is the period start in epoch seconds.
    // Temporary: built from client-side polling; later the server sends the candles.
    const int64_t nowSec = QDateTime::currentSecsSinceEpoch();
    const int64_t currCandleTime = nowSec - nowSec % _timeframeSec;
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
