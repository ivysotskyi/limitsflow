#pragma once

#include <functional>

#include <QObject>

class MarketDataModel : public QObject
{
	Q_OBJECT;
	Q_PROPERTY(double lastPrice READ getLastPrice WRITE setLastPrice NOTIFY lastPriceChanged)

public:
	MarketDataModel(QObject* parent = nullptr);

	Q_INVOKABLE void placeOrder(double price, double amount, const QString& side, const QString& orderType);

	void setPlaceOrderFunc(std::function <void(double price, double amount, const QString& side, const QString& orderType)> func)
	{
		_placeOrderFunc = func;
	}

	double getLastPrice() const;
	void setLastPrice(double);

	void addOrder();

signals:
	void lastPriceChanged();

private:
	double _lastPrice = 1.;
	std::function <void(double price, double amount, const QString& side, const QString& orderType)> _placeOrderFunc;
};