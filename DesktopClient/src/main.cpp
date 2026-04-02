#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSettings>
#include <QTimer>

#include "models/MarketDataModel.h"

class RESTApiConnection
{
public:
    RESTApiConnection(const QString ip, int port)
		: _ip(ip)
        , _port(port)
    {
    }

    void placeOrder(double price, double amount, QString side, QString orderType)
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

    void startMarketDataPolling(MarketDataModel& marketDataModel, int timeIntervalMsec)
    {
        QUrl url("http://" + _ip + ":" + QString::number(_port) + "/ticker/price?symbol=" + _symbol);
        QNetworkRequest request(url);

        QNetworkReply* reply = pricePollManager.get(request);

        QObject::connect(reply, &QNetworkReply::finished,
            [this, reply, &marketDataModel, timeIntervalMsec]() {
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
                    }
                    else {
                        qWarning() << "Invalid JSON response";
                    }
                }

                reply->deleteLater(); // free memory

                // schedule next poll
                QTimer::singleShot(timeIntervalMsec, &marketDataModel,
                    [this, &marketDataModel, timeIntervalMsec]() {
                        startMarketDataPolling(marketDataModel, timeIntervalMsec);
                    });
            });
    }
private:
    const QString _ip;
    int _port = 0;
    QString _symbol = "BTC"; // TODO make configurable later
    QNetworkAccessManager pricePollManager;
};

int main(int argc, char *argv[])
{
#if defined(Q_OS_WIN) && QT_VERSION_CHECK(5, 6, 0) <= QT_VERSION && QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif

    QGuiApplication app(argc, argv);

    QCoreApplication::setOrganizationName("LimitsFlow");
    QCoreApplication::setApplicationName("LimitsFlowDesktop");

    QSettings settings("config.ini", QSettings::IniFormat);
    settings.setValue("network/ip", "127.0.0.1");
    settings.setValue("network/port", 33912);

    RESTApiConnection restApiConnection(
        settings.value("network/ip").toString(),
		settings.value("network/port").toInt());

    MarketDataModel marketDataModel;
    marketDataModel.setPlaceOrderFunc([&restApiConnection](double price, double amount, const QString& side, const QString& orderType) {
        restApiConnection.placeOrder(price, amount, side, orderType);
	});
    
    restApiConnection.startMarketDataPolling(marketDataModel, 100);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("marketDataModel", &marketDataModel);
    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}
