#include "ThroughputBenchmark.h"

#include "OrdersMatcher.h"
#include "OrdersMatcherArray.h"
#include "TickerEngine.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>

// Helper: compute and print latency percentiles (nanoseconds -> us)
static void reportLatencies(const std::string& tag, const std::vector<uint64_t>& orderLatencies, uint64_t tradesExecuted)
{
    if (orderLatencies.empty()) {
        std::cout << tag << ": no samples" << std::endl;
        return;
    }

    std::vector<uint64_t> lat = orderLatencies;
    std::sort(lat.begin(), lat.end());
    auto percentile = [&](double p) {
        uint32_t index = static_cast<uint32_t>(std::ceil((p / 100.0) * lat.size()));
        if (index == 0) index = 1;
        if (index > lat.size()) index = lat.size();
        return lat[index - 1];
    };

    const uint64_t p50 = percentile(50.0);
    const uint64_t p75 = percentile(75.0);
    const uint64_t p90 = percentile(90.0);
    const uint64_t p95 = percentile(95.0);
    const uint64_t p99 = percentile(99.0);
    const uint64_t p999 = percentile(99.9);
    const uint64_t p9999 = percentile(99.99);
    const uint64_t p99999 = percentile(99.999);
    const uint64_t p999999 = percentile(99.9999);
    const uint64_t average = std::accumulate(lat.begin(), lat.end(), uint64_t{0}) / lat.size();

    std::cout << tag << " orders/trades: " << lat.size() << "/" << tradesExecuted << std::endl
              << "p50=" << (p50 / 1000.0) << "us " << std::endl
              << "p75=" << (p75 / 1000.0) << "us " << std::endl
              << "p90=" << (p90 / 1000.0) << "us " << std::endl
              << "p95=" << (p95 / 1000.0) << "us " << std::endl
              << "p99=" << (p99 / 1000.0) << "us " << std::endl
              << "p99.9=" << (p999 / 1000.0) << "us " << std::endl
              << "p99.99=" << (p9999 / 1000.0) << "us " << std::endl
              << "p99.999=" << (p99999 / 1000.0) << "us " << std::endl
              << "p99.9999=" << (p999999 / 1000.0) << "us " << std::endl
              << "avg=" << (average / 1000.0) << "us" << std::endl
              << std::endl;
}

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
    OrdersMatcherArray matcher(onTrade, 100000, 50000000);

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
        std::cout << "orders/trades: " << ordersToSubmit << "/" << tradesExecuted << " in "
                  << std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count() << " ms. ";
        reportLatencies("Limit batch", orderLatencies, tradesExecuted);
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
    OrdersMatcherArray matcher(onTrade, 200000, 10000000);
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
    std::cout << "sparse benchmark orders/trades: " << testOrders << "/" << tradesExecuted << " in "
              << std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count() << " ms. ";
    reportLatencies("Sparse benchmark", orderLatencies, tradesExecuted);

    std::cout << "runSparsePriceLevelBenchmark finished" << std::endl;
}

template <typename Matcher>
void runMarketMakerDumpBenchmarkScenario(const std::string& matcherName)
{
    std::cout << "runMarketMakerDumpBenchmarkScenario(" << matcherName << ") start" << std::endl;

    uint64_t tradesExecuted = 0;
    auto onTrade = [&tradesExecuted](const Trade& t) {
        ++tradesExecuted;
    };

    Matcher matcher(onTrade);
    uint64_t orderId = 0;

    constexpr uint32_t initialLevels = 40000;
    constexpr int64_t basePrice = 100000;
    constexpr uint32_t ordersPerLevel = 64;
    constexpr uint32_t orderQuantity = 100;
    constexpr uint32_t supportBase = 98000; // kept for historical compatibility
    constexpr uint32_t supportLevels = 32;
    constexpr uint32_t supportWallOrders = 50;
    constexpr uint32_t supportWallQuantity = 200;
    constexpr uint32_t dumpIterations = 80000;

    std::mt19937_64 rng(123456789);
    std::uniform_int_distribution<int64_t> bidPriceDist(0, basePrice - 1);

    std::cout << "building deep contiguous book around " << basePrice << std::endl;
    for (uint32_t level = 0; level < initialLevels; ++level)
    {
        const int64_t buyPrice = basePrice - level;
        for (uint32_t i = 0; i < ordersPerLevel; ++i)
        {
            matcher.submit(Order{ ++orderId, buyPrice, orderQuantity, OrderSide::Buy, OrderType::Limit });
        }
    }

    std::cout << "creating a layered support wall starting at " << supportBase << std::endl;
    for (uint32_t level = 0; level < supportLevels; ++level)
    {
        const int64_t wallPrice = supportBase - level;
        for (uint32_t i = 0; i < supportWallOrders; ++i)
        {
            matcher.submit(Order{ ++orderId, wallPrice, supportWallQuantity, OrderSide::Buy, OrderType::Limit });
        }
    }

    std::vector<uint64_t> orderLatencies;

    auto recordOrder = [&](const Order& order) {
        const auto start = std::chrono::high_resolution_clock::now();
        matcher.submit(order);
        const auto end = std::chrono::high_resolution_clock::now();
        orderLatencies.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
    };

    std::cout << "running market dump with random buy limit orders" << std::endl;
    for (uint32_t i = 0; i < dumpIterations; ++i)
    {
        // random buy limit orders needed to rebalance the tree-like structure in benchmark and see how array is better than map
        recordOrder(Order{ ++orderId, bidPriceDist(rng), orderQuantity, OrderSide::Buy, OrderType::Limit });
        recordOrder(Order{ ++orderId, 0, orderQuantity, OrderSide::Sell, OrderType::Market });
    }

    reportLatencies(matcherName, orderLatencies, tradesExecuted);
}

void runMarketMakerDumpBenchmark()
{
    std::cout << "runMarketMakerDumpBenchmark start" << std::endl;
    runMarketMakerDumpBenchmarkScenario<OrdersMatcher>("OrdersMatcher(std::map)");
    runMarketMakerDumpBenchmarkScenario<OrdersMatcherArrayTemplate<200000, 10000000>>("OrdersMatcherArray<200000,10M>");
    std::cout << "runMarketMakerDumpBenchmark finished" << std::endl;
}
