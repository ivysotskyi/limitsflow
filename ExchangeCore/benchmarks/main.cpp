#include "ThroughputBenchmark.h"

int main()
{
    runThroughputTests();
    runMatcherPerformanceTest();
    runSparsePriceLevelBenchmark();
    return 0;
}