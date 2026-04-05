#include "ThroughputBenchmark.h"
#include "TickerEngine.h"

#include <iostream>
#include <chrono>

void runThroughputTests()
{
    std::cout << "runThroughputTests start" << std::endl;

    TickerEngine engine;
    auto& ring = engine.getRing();

    std::atomic<bool> producerRunning{true};
    std::atomic<uint64_t> sent{0};
    std::atomic<uint64_t> ringFull{0};

    engine.start();

    std::thread prdocucer([&] {
        Order order;

        while (producerRunning.load(std::memory_order_relaxed)) {
            if (ring.push(order)) {
                ++sent;
            } else {
                ++ringFull;
            }
        }
    });

    const uint32_t pushDurationSec = 5;
    std::this_thread::sleep_for(std::chrono::seconds(pushDurationSec));
    
    producerRunning.store(false);
    prdocucer.join();
    
    engine.stop();

    uint64_t sentPerSec = sent / pushDurationSec;
    uint64_t ringFullPerSec = ringFull / pushDurationSec;

    std::cout << "Throughput: " << sentPerSec << " orders sent per sec" << std::endl;
    std::cout << "Taildrops: " << ringFullPerSec << " orders drops per sec" << std::endl;
}