#include "SpscRingBuffer.h"
#include "Order.h"
#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>

void runRingBufferBenchmark()
{
    std::cout << "runRingBufferBenchmark start" << std::endl;

    constexpr uint64_t itemsPerIteration = 10'000'000; // 10M items per iteration
    constexpr int iterations = 10;
    constexpr uint32_t ringCapacity = 8192;

    struct Padded { uint64_t v; char pad[56]; };

    // Use a padded struct to avoid false sharing between producer and consumer
    SpscRingBuffer<uint64_t, ringCapacity> buffer;


    uint64_t totalProduced = 0;
    uint64_t totalConsumed = 0;
    uint64_t totalRetryPushes = 0;
    uint64_t totalMismatches = 0;

    for (int iter = 0; iter < iterations; ++iter) {
        uint64_t produced = 0;
        uint64_t consumed = 0;
        uint64_t retryPushes = 0;
        uint64_t mismatches = 0;

        auto start = std::chrono::high_resolution_clock::now();

        std::thread producer([&]() {
            for (uint64_t i = 0; i < itemsPerIteration; ++i) {
                while (true) {
                    if (buffer.push(i)) {
                        ++produced;
                        break;
                    } else {
                        ++retryPushes; // transient push retry
                        std::this_thread::yield();
                    }
                }
            }
        });

        std::thread consumer([&]() {
            uint64_t v;
            uint64_t expected = 0;
            while (consumed < itemsPerIteration) {
                if (buffer.pop(v)) {
                    if (v != expected) {
                        ++mismatches;
                    }
                    ++expected;
                    ++consumed;
                } else {
                    std::this_thread::yield();
                }
            }
        });

        producer.join();
        consumer.join();

        auto end = std::chrono::high_resolution_clock::now();
        const double seconds = std::chrono::duration_cast<std::chrono::duration<double>>(end - start).count();

        const uint64_t producedThis = produced;
        const uint64_t consumedThis = consumed;
        const uint64_t tailDropsThis = retryPushes;

        const uint64_t ops = static_cast<uint64_t>(itemsPerIteration / seconds);
        std::cout << "RingBuffer iteration " << (iter + 1) << ": " << itemsPerIteration 
              << " items in " << seconds << " s -> " << ops << " ops/sec"
              << "  produced=" << producedThis << " consumed=" << consumedThis << " retry_pushes=" << tailDropsThis << " mismatches=" << mismatches << std::endl;

        totalProduced += producedThis;
        totalConsumed += consumedThis;
        // accumulate drops and mismatches
        totalRetryPushes += tailDropsThis;
        totalMismatches += mismatches;
    }
    std::cout << "RingBuffer benchmark total: produced=" << totalProduced << " consumed=" << totalConsumed << " retry_pushes=" << totalRetryPushes << " mismatches=" << totalMismatches << std::endl;
    std::cout << "runRingBufferBenchmark finished" << std::endl;
}

void runRingBufferOrderBenchmark()
{
    std::cout << "runRingBufferOrderBenchmark start" << std::endl;

    constexpr uint64_t itemsPerIteration = 10'000'000; // 10M items per iteration
    constexpr int iterations = 10;
    constexpr uint32_t ringCapacity = 8192;

    SpscRingBuffer<Order, ringCapacity> buffer;

    uint64_t totalProduced = 0;
    uint64_t totalConsumed = 0;
    uint64_t totalRetryPushes = 0;
    uint64_t totalMismatches = 0;
    uint64_t totalOps = 0;
    uint64_t totalMilliseconds = 0;

    for (int iter = 0; iter < iterations; ++iter) {
        uint64_t produced = 0;
        uint64_t consumed = 0;
        uint64_t retryPushes = 0;
        uint64_t mismatches = 0;

        auto start = std::chrono::high_resolution_clock::now();

        std::thread producer([&]() {
            for (uint64_t i = 0; i < itemsPerIteration; ++i) {
                Order o;
                o.id = i;
                o.price = static_cast<int64_t>(i & 1024);
                o.quantity = 1;
                o.side = (i % 2 == 0) ? OrderSide::Buy : OrderSide::Sell;
                o.type = OrderType::Limit;

                while (true) {
                    if (buffer.push(o)) {
                        ++produced;
                        break;
                    } else {
                        ++retryPushes;
                        std::this_thread::yield();
                    }
                }
            }
        });

        std::thread consumer([&]() {
            Order v;
            uint64_t expected = 0;
            while (consumed < itemsPerIteration) {
                if (buffer.pop(v)) {
                    // validate sequence id produced by producer
                    if (v.id != expected) {
                        ++mismatches;
                    }
                    ++expected;
                    ++consumed;
                } else {
                    std::this_thread::yield();
                }
            }
        });

        producer.join();
        consumer.join();

        auto end = std::chrono::high_resolution_clock::now();
        const double seconds = std::chrono::duration_cast<std::chrono::duration<double>>(end - start).count();

        
        totalProduced += produced;
        totalConsumed += consumed;
        totalRetryPushes += retryPushes;
        totalMismatches += mismatches;

        const uint64_t ops = static_cast<uint64_t>(itemsPerIteration / seconds);
        std::cout << "RingBuffer(Order) iteration " << (iter + 1) << ": " << itemsPerIteration 
                  << " items in " << seconds << " s -> " << ops << " ops/sec"
                  << "  produced=" << produced << " consumed=" << consumed << " retry_pushes=" << retryPushes << std::endl;

        totalOps += itemsPerIteration;
        totalMilliseconds += std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    }

    std::cout << "RingBuffer(Order) benchmark total: produced=" << totalProduced << " consumed=" << totalConsumed << " retry_pushes=" << totalRetryPushes << std::endl;
    std::cout << "RingBuffer(Order) total mismatches=" << totalMismatches << std::endl;
    std::cout << "Average: " << double(totalOps/ totalMilliseconds) / 1000 << " Mops/sec" << std::endl;
    std::cout << "runRingBufferOrderBenchmark finished" << std::endl;
}
