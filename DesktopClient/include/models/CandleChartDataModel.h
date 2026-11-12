#pragma once

#include <QObject>
#include <QVariantMap>
#include <QVector>
#include <QAbstractListModel>



class CandleChartDataModel : public QObject
{
    Q_OBJECT

    Q_PROPERTY(double minPrice READ getMinPrice NOTIFY minPriceChanged)
    Q_PROPERTY(double maxPrice READ getMaxPrice NOTIFY maxPriceChanged)
    Q_PROPERTY(int count READ candlesCount NOTIFY countChanged)
    // Candle period in seconds. The timeframe defines *which* data the model holds (the
    // server will send candles per timeframe), so it is a model property, not view state.
    Q_PROPERTY(int timeframeSec READ getTimeframeSec WRITE setTimeframeSec NOTIFY timeframeSecChanged)
    // Like the timeframe, the symbol defines which data the model holds.
    Q_PROPERTY(QString symbol READ getSymbol WRITE setSymbol NOTIFY symbolChanged)
    // [{ seconds: 5, label: "5s" }, ...] for the timeframe buttons.
    Q_PROPERTY(QVariantList supportedTimeframes READ getSupportedTimeframes CONSTANT)

public:
    static constexpr int defaultTimeframeSec = 60;

    explicit CandleChartDataModel(QObject* parent = nullptr);

    int getTimeframeSec() const;
    // Unsupported values are ignored. Switching clears the candles: they belong to the old
    // timeframe. Later this is where the history for the new timeframe gets requested.
    void setTimeframeSec(int timeframeSec);
    QVariantList getSupportedTimeframes() const;

    QString getSymbol() const;
    // Switching clears the candles: they belong to the old symbol.
    void setSymbol(const QString& symbol);

    void addCandle(int64_t timestamp, double open, double high, double low, double close);
    
    int candlesCount() const;
    double getMinPrice() const;
    double getMaxPrice() const;
    bool updateMinPrice(double);
    bool updateMaxPrice(double);
    void updateLastPrice(double);

    Q_INVOKABLE QVariantMap getCandle(int index) const;

    struct CandlestickData
    {
        int64_t timestamp = 0;
        double open = 0;
        double high = 0;
        double low = 0;
        double close = 0;

        QVariantMap toQVariantMap() const;
    };

    // Direct read-only access for C++ consumers (e.g. ChartViewport), avoiding the
    // QVariantMap conversion that getCandle() does for QML.
    const QVector<CandlestickData>& candles() const;

    // Replaces all candles at once, like Qt's beginResetModel()/endResetModel().
    // Empty list = clear (timeframe switch). Later: the history snapshot from the server.
    void resetCandles(const QVector<CandlestickData>& candles = {});

signals:

    void candleChanged(int index);
    void minPriceChanged();
    void maxPriceChanged();
    void countChanged();
    void timeframeSecChanged();
    void symbolChanged();
    // All candles were replaced; views should drop their state (scroll position, zoom).
    void candlesReset();

private:
    int _timeframeSec = defaultTimeframeSec;
    QString _symbol;
    double _minPrice;
    double _maxPrice;
    QVector<CandlestickData> _candles;
};