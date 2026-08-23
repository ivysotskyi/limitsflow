#include "ThroughputBenchmark.h"

int main()
{
    runRingBufferBenchmark();
    runRingBufferOrderBenchmark();
    runMatcherPerformanceTest();
    runSparsePriceLevelBenchmark();
    runMarketMakerDumpBenchmark();
    return 0;
}