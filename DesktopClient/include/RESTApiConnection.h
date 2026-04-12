#pragma once

#include <QString>
#include <QNetworkAccessManager>

class MarketDataModel;

class RESTApiConnection
{
public:
    RESTApiConnection(const QString& ip, int port);

    void placeOrder(double price, double amount, QString side, QString orderType);

    void startMarketDataPolling(MarketDataModel& marketDataModel, int timeIntervalMsec);

private:
    const QString _ip;
    int _port = 0;
    QString _symbol = "BTC"; // TODO make configurable later
    QNetworkAccessManager pricePollManager;
};