#include "OrdersMatcher.h"
#include "LimitsFlowJson.h"

int main()
{
    double lastPrice = 199.5;

    auto tradesSink = [&lastPrice](const Trade& trade)
        {
            lastPrice = trade.price;
        };

    auto priceGetter = [&lastPrice]()
        {
            return lastPrice;
		};

    OrdersMatcher ordersMatcher(tradesSink);
    JsonCmdServer server;
	server.setPriceGetter(priceGetter);
    server.start();
    return 0;
}