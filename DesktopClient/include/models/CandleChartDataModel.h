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

public:
    explicit CandleChartDataModel(QObject* parent = nullptr);

    void addCandle(int64_t timestamp, double open, double high, double low, double close);
    
    int candlesCount() const;
    double getMinPrice() const;
    double getMaxPrice() const;
    bool updateMinPrice(double);
    bool updateMaxPrice(double);
    void updateLastPrice(double);

    Q_INVOKABLE QVariantMap getCandle(int index) const;
    
signals:

    void candleChanged(int index);
    void minPriceChanged();
    void maxPriceChanged();
    void countChanged();

private:
    struct CandlestickData
    {
        int64_t timestamp = 0;
        double open = 0;
        double high = 0;
        double low = 0;
        double close = 0;

        QVariantMap toQVariantMap() const;
    };
    double _minPrice;
    double _maxPrice;
    QVector<CandlestickData> _candles;
};