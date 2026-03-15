#include "models/MarketDataModel.h"

MarketDataModel::MarketDataModel(QObject* parent)
	: QObject(parent)
{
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
