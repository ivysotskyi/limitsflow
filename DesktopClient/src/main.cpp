#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlEngine>
#include <QSettings>

#include "RESTApiConnection.h"
#include "models/CandleChartDataModel.h"
#include "models/MarketDataModel.h"
#include "views/CandlestickChartItem.h"

int main(int argc, char *argv[])
{
#if defined(Q_OS_WIN) && QT_VERSION_CHECK(5, 6, 0) <= QT_VERSION && QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif

    QGuiApplication app(argc, argv);

    QCoreApplication::setOrganizationName("LimitsFlow");
    QCoreApplication::setApplicationName("LimitsFlowDesktop");

    QSettings settings("config.ini", QSettings::IniFormat);
    
    // TODO make UI for these settings later
    settings.setValue("network/ip", "127.0.0.1");
    settings.setValue("network/port", 33912);
    settings.setValue("dynamic_settings/timer_price_polling_interval_msec", 200);
    settings.setValue("market/symbol", "BTCUSD");

    // One source for the symbol: the REST connection requests its data, the chart shows its name.
    const QString symbol = settings.value("market/symbol").toString();

    RESTApiConnection restApiConnection(
        settings.value("network/ip").toString(),
		settings.value("network/port").toInt(),
        symbol);


    MarketDataModel marketDataModel;
    marketDataModel.setPlaceOrderFunc([&restApiConnection](double price, double amount, const QString& side, const QString& orderType) {
        restApiConnection.placeOrder(price, amount, side, orderType);
	});

    CandleChartDataModel candleChartDataModel;
    candleChartDataModel.setSymbol(symbol);

    const int timeIntervalMsec = settings.value("dynamic_settings/timer_price_polling_interval_msec").toInt();
    restApiConnection.startMarketDataPolling(marketDataModel, candleChartDataModel, timeIntervalMsec);

    // Makes the C++ chart usable in QML as `import LimitsFlow 1.0` + `CandlestickChartItem { }`.
    // Unlike a context property (one shared object), a registered type can be instantiated
    // by QML any number of times, each with its own properties.
    qmlRegisterType<CandlestickChartItem>("LimitsFlow", 1, 0, "CandlestickChartItem");

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("marketDataModel", &marketDataModel);
    engine.rootContext()->setContextProperty("candleChartDataModel", &candleChartDataModel);
    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}
