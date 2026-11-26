#include "RESTApiConnection.h"

#include "models/CandleChartDataModel.h"
#include "models/MarketDataModel.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QTimer>

RESTApiConnection::RESTApiConnection(const QString& ip, int port, const QString& symbol)
    : _ip(ip)
    , _port(port)
    , _symbol(symbol)
{
}

void RESTApiConnection::placeOrder(double price, double amount, QString side, QString orderType)
{
    if (side != "buy" && side != "sell") {
        qWarning() << "Invalid side:" << side;
        return;
    }

    if (orderType != "limit" && orderType != "market") {
        qWarning() << "Invalid order type:" << orderType;
        return;
    }

    if (amount <= 0) {
        qWarning() << "Quantity must be positive:" << amount;
        return;
    }

    if (price <= 0 && orderType == "limit") {
        qWarning() << "Price must be positive for limit orders:" << price;
        return;
    }

    QString queryParams =
        "?symbol=" + _symbol +
        "&side=" + side +
        "&quantity=" + QString::number(amount) +
        "&type=" + orderType;
    if (orderType == "limit")
        queryParams += "&price=" + QString::number(price);

    QUrl url("http://" + _ip + ":" + QString::number(_port) + "/order" + queryParams);
    QNetworkRequest request(url);

    QNetworkReply* reply = pricePollManager.get(request);

    QObject::connect(reply, &QNetworkReply::finished,
        [this, reply]() {
            if (reply->error() != QNetworkReply::NoError) {
                qWarning() << "Network error:" << reply->errorString();
            }
            else {
                QByteArray data = reply->readAll();
                QJsonDocument doc = QJsonDocument::fromJson(data);

                if (doc.isObject()) {
                    QJsonObject obj = doc.object();
                }
                else {
                    qWarning() << "Invalid JSON response";
                }
            }

            reply->deleteLater(); // free memory
        });
}

void RESTApiConnection::startMarketDataPolling(MarketDataModel& marketDataModel, CandleChartDataModel& chartModel, int timeIntervalMsec)
{
    QUrl url("http://" + _ip + ":" + QString::number(_port) + "/ticker/price?symbol=" + _symbol);
    QNetworkRequest request(url);

    QNetworkReply* reply = pricePollManager.get(request);

    QObject::connect(reply, &QNetworkReply::finished,
        [this, reply, &marketDataModel, &chartModel, timeIntervalMsec]() {
            if (reply->error() != QNetworkReply::NoError) {
                qWarning() << "Network error:" << reply->errorString();
            }
            else {
                QByteArray data = reply->readAll();
                QJsonDocument doc = QJsonDocument::fromJson(data);

                if (doc.isObject()) {
                    QJsonObject obj = doc.object();
                    double price = obj["price"].toDouble();
                    marketDataModel.setLastPrice(price); // set parsed price
                    chartModel.updateLastPrice(price);
                }
                else {
                    qWarning() << "Invalid JSON response";
                }
            }

            reply->deleteLater(); // free memory

            // schedule next poll
            QTimer::singleShot(timeIntervalMsec, &marketDataModel,
                [this, &marketDataModel, &chartModel, timeIntervalMsec]() {
                    startMarketDataPolling(marketDataModel, chartModel, timeIntervalMsec);
                });
        });
}
