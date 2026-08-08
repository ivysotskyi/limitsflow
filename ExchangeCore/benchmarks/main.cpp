#include "ThroughputBenchmark.h"

int main()
{
    runThroughputTests();
    runMatcherPerformanceTest();
    runSparsePriceLevelBenchmark();
    runMarketMakerDumpBenchmark();
    return 0;
}