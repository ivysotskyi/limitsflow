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

    std::cout << "runThroughputTests finished" << std::endl;
}

void runMatcherPerformanceTest()
{
    std::cout << "runMatcherPerformanceTest start" << std::endl;

    uint64_t tradesExecuted = 0;

    auto onTrade = [&tradesExecuted](const Trade& t) {
        ++tradesExecuted;
        };

    OrdersMatcher matcher(onTrade);

    uint64_t orderId = 0;

    std::cout << "adding 100M limit orders..." << std::endl;

    // create limit orders around price 45k-55k to fill the order book
    for (int i = 0; i < 1000; ++i)
    {
        auto start_time = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < 50000; ++i)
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
        std::cout << "Added 100k orders in " << std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count() << " ms." << "Total limit orders: " << orderId << std::endl;
    }
    std::cout << "finished adding 100M limit orders" << std::endl;

    std::cout << "executing trades..." << std::endl;
    // trade execution test - submit limit orders around price 43-57k to trigger trades and measure execution time
    const int ordersToSubmit = 1000000;
    for (int i = 0; i < 20; ++i)
    {
        tradesExecuted = 0;
        auto start_time = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < ordersToSubmit; ++i)
        {
            const int64_t price = 43000 + (std::rand() % 14000); // random price between 43000 and 57000
            const int16_t quantity = 1 + (std::rand() % 5000); // random quantity between 1 and 5000

            matcher.submit(Order{ ++orderId, price, quantity,
                std::rand()%2 == 0 ? OrderSide::Sell : OrderSide::Buy,
                OrderType::Limit });
        }
        auto end_time = std::chrono::high_resolution_clock::now();
        std::cout << "orders/trades: " << ordersToSubmit << "/" << tradesExecuted << " in " << std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count() << " ms." << std::endl;
    }
    std::cout << "executing trades" << std::endl;

    std::cout << "runMatcherPerformanceTest finished" << std::endl;
}