#include "ThroughputBenchmark.h"
#include "OrdersMatcherBenchmark.h"

int main()
{
    runOrdersMatcherFillLimits();
    runOrdersMatcherLimitsAndMarkets();
    runThroughputTests();
    return 0;
}