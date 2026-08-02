#include "ThroughputBenchmark.h"
#include "TickerEngine.h"
#include "OrdersMatcherArray.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
#include <vector>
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

    const uint32_t pushDurationSec = 1;
    std::this_thread::sleep_for(std::chrono::seconds(pushDurationSec));
    
    producerRunning.store(false);
    prdocucer.join();
    
    engine.stop();

    uint64_t sentPerSec = sent / pushDurationSec;
    uint64_t ringFullPerSec = ringFull / pushDurationSec;

    std::cout << "Throughput: " << sentPerSec << " orders sent per sec" << std::endl;
    std::cout << "Taildrops: " << ringFullPerSec << " orders drops per sec" << std::endl;

    std::cout << "runThroughputTests finished" << std::endl;
}

void runMatcherPerformanceTest()
{
    std::cout << "runMatcherPerformanceTest start" << std::endl;

    uint64_t tradesExecuted = 0;

    auto onTrade = [&tradesExecuted](const Trade& t) {
        ++tradesExecuted;
        };

    //OrdersMatcher matcher(onTrade);
    OrdersMatcherArray<100000, 150000000> matcher(onTrade);

    uint64_t orderId = 0;

    std::cout << "adding 20M limit orders..." << std::endl;

    // create limit orders around price 45k-55k to fill the order book
    for (int i = 0; i < 20; ++i)
    {
        auto start_time = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < 500000; ++i)
        {
            // buy orders
            int64_t price = 45000 + (std::rand() % 5000); // random price between 45000 and 50000
            int16_t quantity = 50 + (std::rand() % 450); // random quantity between 50 and 500

            matcher.submit(Order{ ++orderId, price, quantity,OrderSide::Buy, OrderType::Limit });

            // sell orders
            price = 50000 + (std::rand() % 5000); // random price between 50000 and 55000
            quantity = 50 + (std::rand() % 450); // random quantity between 50 and 500

            matcher.submit(Order{ ++orderId, price, quantity,OrderSide::Sell, OrderType::Limit });
        }
        auto end_time = std::chrono::high_resolution_clock::now();
        std::cout << "Added 1M orders in " << std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count() << " ms." << "Total limit orders: " << orderId << std::endl;
    }
    std::cout << "finished adding 20M limit orders" << std::endl;

    std::cout << "executing trades..." << std::endl;
    // trade execution test - submit limit orders around price 43-57k to trigger trades and measure execution time
    const int ordersToSubmit = 1000000;
    for (int i = 0; i < 10; ++i)
    {
        tradesExecuted = 0;
        std::vector<uint64_t> orderLatencies;
        orderLatencies.reserve(ordersToSubmit);

        auto start_time = std::chrono::high_resolution_clock::now();
        for (int j = 0; j < ordersToSubmit; ++j)
        {
            const int64_t price = 43000 + (std::rand() % 14000); // random price between 43000 and 57000
            const int16_t quantity = 1 + (std::rand() % 5000); // random quantity between 1 and 5000

            const auto order_start = std::chrono::high_resolution_clock::now();
            matcher.submit(Order{ ++orderId, price, quantity,
                std::rand() % 2 == 0 ? OrderSide::Sell : OrderSide::Buy,
                OrderType::Limit });
            const auto order_end = std::chrono::high_resolution_clock::now();

            orderLatencies.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(order_end - order_start).count());
        }
        auto end_time = std::chrono::high_resolution_clock::now();

        std::sort(orderLatencies.begin(), orderLatencies.end());
        auto percentile = [&](double p) {
            const uint32_t index = static_cast<uint32_t>(std::ceil((p / 100.0) * orderLatencies.size()));
            return orderLatencies[index - 1];
        };

        const uint64_t p50 = percentile(50.0);
        const uint64_t p90 = percentile(90.0);
        const uint64_t p99 = percentile(99.0);
        const uint64_t p999 = percentile(99.9);
        const uint64_t p9999 = percentile(99.99);
        const uint64_t p99999 = percentile(99.999);
        const uint64_t p999999 = percentile(99.9999);
        const uint64_t average = std::accumulate(orderLatencies.begin(), orderLatencies.end(), uint64_t{0}) / orderLatencies.size();

        std::cout << "orders/trades: " << ordersToSubmit << "/" << tradesExecuted << " in "
                  << std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count() << " ms. "
                  << "latency p50=" << (p50 / 1000.0) << "us p90=" << (p90 / 1000.0)
                  << "us p99=" << (p99 / 1000.0) << "us p99.9=" << (p999 / 1000.0)
                  << "us p99.99=" << (p9999 / 1000.0) << "us "
                  << "p99.999=" << (p99999 / 1000.0) << "us "
                  << "p99.9999=" << (p999999 / 1000.0) << "us "
                  << "us avg=" << (average / 1000.0) << "us" << std::endl;
    }
    std::cout << "executing trades" << std::endl;

    std::cout << "runMatcherPerformanceTest finished" << std::endl;
}

void runSparsePriceLevelBenchmark()
{
    std::cout << "runSparsePriceLevelBenchmark start" << std::endl;

    uint64_t tradesExecuted = 0;
    auto onTrade = [&tradesExecuted](const Trade& t) {
        ++tradesExecuted;
    };

    //OrdersMatcher matcher(onTrade);
    OrdersMatcherArray<200000, 10000000> matcher(onTrade);
    uint64_t orderId = 0;

    constexpr int priceLevelsPerSide = 1000;
    constexpr int priceGap = 50;
    constexpr int64_t basePrice = 100;
    constexpr int ordersPerLevel = 1000;
    constexpr int testOrders = 500000;

    const int64_t buyHighPrice = basePrice + priceLevelsPerSide * priceGap;
    const int64_t sellHighPrice = buyHighPrice + 1;

    std::cout << "adding sparse price levels with " << priceGap << " gaps" << std::endl;
    for (int level = 0; level < priceLevelsPerSide; ++level)
    {
        const int64_t buyPrice = buyHighPrice - level * priceGap;
        const int64_t sellPrice = sellHighPrice + level * priceGap;
        const int64_t quantity = 1;

        for (int i = 0; i < ordersPerLevel; ++i)
        {
            matcher.submit(Order{ ++orderId, buyPrice, quantity, OrderSide::Buy, OrderType::Limit });
            matcher.submit(Order{ ++orderId, sellPrice, quantity, OrderSide::Sell, OrderType::Limit });
        }
    }

    std::cout << "finished adding sparse levels" << std::endl;
    std::cout << "executing sparse benchmark orders..." << std::endl;

    std::vector<uint64_t> orderLatencies;
    orderLatencies.reserve(testOrders);

    auto start_time = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < testOrders; ++i)
    {
        const bool submitBuy = (std::rand() % 2 == 0);
        const int64_t quantity = 10;

        const auto order_start = std::chrono::high_resolution_clock::now();
        matcher.submit(Order{ ++orderId, 0, quantity,
            submitBuy ? OrderSide::Buy : OrderSide::Sell,
            OrderType::Market });
        const auto order_end = std::chrono::high_resolution_clock::now();

        orderLatencies.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(order_end - order_start).count());
    }
    auto end_time = std::chrono::high_resolution_clock::now();

    std::sort(orderLatencies.begin(), orderLatencies.end());
    auto percentile = [&](double p) {
        const uint32_t index = static_cast<uint32_t>(std::ceil((p / 100.0) * orderLatencies.size()));
        return orderLatencies[index - 1];
    };

    const uint64_t p50 = percentile(50.0);
    const uint64_t p90 = percentile(90.0);
    const uint64_t p99 = percentile(99.0);
    const uint64_t p999 = percentile(99.9);
    const uint64_t p9999 = percentile(99.99);
    const uint64_t p99999 = percentile(99.999);
    const uint64_t p999999 = percentile(99.9999);
    const uint64_t average = std::accumulate(orderLatencies.begin(), orderLatencies.end(), uint64_t{0}) / orderLatencies.size();

    std::cout << "sparse benchmark orders/trades: " << testOrders << "/" << tradesExecuted << " in "
              << std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count() << " ms. "
              << "latency p50=" << (p50 / 1000.0) << "us p90=" << (p90 / 1000.0)
              << "us p99=" << (p99 / 1000.0) << "us avg=" << (average / 1000.0) << "us" 
              << " p99.9=" << (p999 / 1000.0) << "us "
              << "p99.99=" << (p9999 / 1000.0) << "us "
              << "p99.999=" << (p99999 / 1000.0) << "us "
              << "p99.9999=" << (p999999 / 1000.0) << "us"
              << std::endl;

    std::cout << "runSparsePriceLevelBenchmark finished" << std::endl;
}