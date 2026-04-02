#include "models/MarketDataModel.h"

MarketDataModel::MarketDataModel(QObject* parent)
	: QObject(parent)
{
}

void MarketDataModel::placeOrder(double price, double amount, const QString& side, const QString& orderType)
{
	if(_placeOrderFunc)
		_placeOrderFunc(price, amount, side, orderType);
}

double MarketDataModel::getLastPrice() const
{
	return _lastPrice;
}

void MarketDataModel::setLastPrice(double price)
{
	if (price == _lastPrice)
		return;

	_lastPrice = price;
	emit lastPriceChanged();
}
