#include "OrdersMatcherBenchmark.h"
#include "OrdersMatcher.h"

#include <chrono>
#include <iostream>
#include <random>
#include <atomic>

void runOrdersMatcherFillLimits()
{
    std::cout << "runOrdersMatcherFillLimits start (filling order book with limit orders)" << std::endl;

    std::atomic<uint64_t> inserted{0};

    // We ignore trades here - benchmark focuses on limit-order inserts that populate the book
    OrdersMatcher matcher([&](const Trade&) {});

    const size_t ordersPeriteration = 1000000; // total number of limit orders to submit per iteration
    uint64_t id = 1;

    // Random generators for realistic prices and sizes
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<int64_t> buyPriceDist(10000, 20000);  // buy side price band
    std::uniform_int_distribution<int64_t> sellPriceDist(20100, 30000); // sell side price band
    std::uniform_int_distribution<int64_t> qtyDist(1, 100);              // varied sizes

    auto start = std::chrono::high_resolution_clock::now();

    const size_t inerations = 20; // repeat the process to measure book fill performance
    for (size_t j = 0; j < inerations; ++j)
    {
        for (size_t i = 0; i < ordersPeriteration; ++i)
        {
            if ((i & 1) == 0) // limit buy orders
            {
                int64_t price = buyPriceDist(gen);
                int64_t qty = qtyDist(gen);
                matcher.submit(Order{ id++, price, qty, OrderSide::Buy, OrderType::Limit });
            }
            else // limit sell orders
            {
                int64_t price = sellPriceDist(gen);
                int64_t qty = qtyDist(gen);
                matcher.submit(Order{ id++, price, qty, OrderSide::Sell, OrderType::Limit });
            }

            ++inserted;
        }

        auto iterationFinish = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = iterationFinish - start;
        start = iterationFinish;

        double secs = elapsed.count();

        std::cout << "Added " << ordersPeriteration << " orders in " << secs << " sec. "
                  << "Total limit orders inserted: " << inserted << std::endl;
    }
}

void runOrdersMatcherLimitsAndMarkets()
{
    std::cout << "runOrdersMatcherLimitsAndMarkets start (limit orders and percentage of market orders)" << std::endl;

    std::atomic<uint64_t> inserted{0};
    std::atomic<uint64_t> tradesExecuted{0};

    OrdersMatcher matcher([&](const Trade&) { tradesExecuted.fetch_add(1, std::memory_order_relaxed); });

    const size_t ordersPerIteration = 1000000; // total orders to submit per iteration
    const int64_t midPrice = 20000;
    const size_t marketOrderFrequency = 3; // inject a market order every N submissions

    uint64_t id = 1;
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<int64_t> buyPriceDist(10000, 20000);
    std::uniform_int_distribution<int64_t> sellPriceDist(20100, 30000);
    std::uniform_int_distribution<int64_t> qtyDist(1, 100);
    std::uniform_int_distribution<int> sideDist(0, 1);

    auto start = std::chrono::high_resolution_clock::now();

    const size_t iterations = 20;
    for (size_t j = 0; j < iterations; ++j)
    {
        for (size_t i = 0; i < ordersPerIteration; ++i)
        {
            if ((i % marketOrderFrequency) == 0)
            {
                // Submit a market order to execute against the current book
                OrderSide marketSide = sideDist(gen) ? OrderSide::Buy : OrderSide::Sell;
                int64_t qty = qtyDist(gen);
                matcher.submit(Order{ id++, 0, qty, marketSide, OrderType::Market });
            }
            else
            {
                // Populate the book with limit orders inside the configured out-of-limits band
                if ((i & 1) == 0)
                {
                    int64_t price = buyPriceDist(gen);
                    int64_t qty = qtyDist(gen);
                    matcher.submit(Order{ id++, price, qty, OrderSide::Buy, OrderType::Limit });
                }
                else
                {
                    int64_t price = sellPriceDist(gen);
                    int64_t qty = qtyDist(gen);
                    matcher.submit(Order{ id++, price, qty, OrderSide::Sell, OrderType::Limit });
                }
            }

            ++inserted;
        }

        auto iterationFinish = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = iterationFinish - start;
        start = iterationFinish;

        double secs = elapsed.count();
        std::cout << "Iteration " << (j + 1) << ": " << ordersPerIteration << " orders submitted in " << secs << " sec. "
                  << "Total submitted orders: " << inserted
                  //interesting effect - number of executed trades exceeds number of market orders
                  //because maker orders could be executed against multtiple limit orders
                  << ", total market trades executed: " << tradesExecuted.load() << std::endl;
    }

    
}
