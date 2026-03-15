#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext.h>
#include <QTimer.h>

#include <random>

#include "models/MarketDataModel.h"

void startMarketDataPolling(MarketDataModel& marketDataModel, int timeIntervalMsec)
{
    marketDataModel.setLastPrice(90000.5); // TODO : remove
    QTimer * timer = new QTimer(&marketDataModel);
    QObject::connect(timer, &QTimer::timeout, [&marketDataModel]() {
		double delta = (std::rand() % 10 - 5) / 10.0; // TODO : implement API connection and get real data
        marketDataModel.setLastPrice(marketDataModel.getLastPrice() + delta);
        });
    timer->start(timeIntervalMsec);
}

int main(int argc, char *argv[])
{
#if defined(Q_OS_WIN) && QT_VERSION_CHECK(5, 6, 0) <= QT_VERSION && QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif

    QGuiApplication app(argc, argv);
    
    MarketDataModel marketDataModel;
    
    startMarketDataPolling(marketDataModel, 100);

    QQmlApplicationEngine engine;
	engine.rootContext()->setContextProperty("marketDataModel", &marketDataModel);
    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}
