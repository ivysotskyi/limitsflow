#pragma once

#include <QObject>

class MarketDataModel : public QObject
{
	Q_OBJECT;
	Q_PROPERTY(double lastPrice READ getLastPrice WRITE setLastPrice NOTIFY lastPriceChanged)

public:
	MarketDataModel(QObject* parent = nullptr);

	double getLastPrice() const;
	void setLastPrice(double);

signals:
	void lastPriceChanged();

private:
	double _lastPrice = 1.;
};