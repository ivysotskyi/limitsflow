#include <gtest/gtest.h>

#include <chrono>
#include <memory>
#include <string>
#include <thread>

#include <httplib.h>

#include "GatewayREST.h"
#include "IDGenerator.h"
#include "ProducerSlotAllocator.h"
#include "TickerContext.h"
#include "TickerEngine.h"
#include "TickersStorage.h"

namespace TestGatewayREST
{
    namespace
    {
        // local port for the test server; the tests run one server at a time
        constexpr int kTestPort = 33913;
    }

    // Each test starts a real GatewayREST on localhost and talks to it over HTTP,
    // so the tests cover the same code path as a real client.
    class GatewayRESTTest : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            tickers.addTicker("BTC", TickerContext{ 10, 1000 });
            tickers.startAll();

            server = std::make_unique<GatewayREST>(tickers, orderIds, producerSlots);
            serverThread = std::thread([this] { server->start(kTestPort); });

            // start() blocks while listening, so wait here until the server answers
            for (int attempt = 0; attempt < 200; ++attempt)
            {
                httplib::Client client("127.0.0.1", kTestPort);
                if (client.Get("/ticker/price?symbol=BTC"))
                {
                    break;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }

        void TearDown() override
        {
            server->stop();
            serverThread.join();
            tickers.stopAll();
        }

        // Sends a GET request and returns the response body ("" if the request failed).
        std::string get(const std::string& target)
        {
            httplib::Client client("127.0.0.1", kTestPort);
            auto res = client.Get(target);
            return res ? res->body : std::string();
        }

        TickersStorage tickers;
        IDGenerator orderIds{ 1 };
        ProducerSlotAllocator producerSlots{ appconfig::kProducerSlots };
        std::unique_ptr<GatewayREST> server;
        std::thread serverThread;
    };

    TEST_F(GatewayRESTTest, ValidBuyLimit_GetOrder_OrderAccepted)
    {
        EXPECT_EQ(get("/order?symbol=BTC&side=buy&type=limit&price=100&quantity=1"),
            R"({"message":"order accepted"})");
    }

    TEST_F(GatewayRESTTest, ValidSellMarket_GetOrder_OrderAccepted)
    {
        EXPECT_EQ(get("/order?symbol=BTC&side=sell&type=market&quantity=1"),
            R"({"message":"order accepted"})");
    }

    // A missing side must be rejected, not silently turned into a buy.
    TEST_F(GatewayRESTTest, MissingSide_GetOrder_InvalidSideError)
    {
        EXPECT_EQ(get("/order?symbol=BTC&type=limit&price=100&quantity=1"),
            R"({"error":"invalid side","symbol":"BTC"})");
    }

    TEST_F(GatewayRESTTest, UnknownSide_GetOrder_InvalidSideError)
    {
        EXPECT_EQ(get("/order?symbol=BTC&side=foo&type=limit&price=100&quantity=1"),
            R"({"error":"invalid side","symbol":"BTC"})");
    }

    // A missing or unknown type must be rejected, not silently turned into a limit order.
    TEST_F(GatewayRESTTest, UnknownType_GetOrder_InvalidTypeError)
    {
        EXPECT_EQ(get("/order?symbol=BTC&side=buy&type=stop&price=100&quantity=1"),
            R"({"error":"invalid type","symbol":"BTC"})");
    }

    TEST_F(GatewayRESTTest, ZeroQuantity_GetOrder_QuantityError)
    {
        EXPECT_EQ(get("/order?symbol=BTC&side=buy&type=limit&price=100&quantity=0"),
            R"({"error":"quantity must be greater than zero","symbol":"BTC"})");
    }

    TEST_F(GatewayRESTTest, UnknownSymbol_GetOrder_SymbolNotFoundError)
    {
        EXPECT_EQ(get("/order?symbol=XYZ&side=buy&type=limit&price=100&quantity=1"),
            R"({"error":"symbol not found","symbol":"XYZ"})");
    }

    TEST_F(GatewayRESTTest, NoSymbol_GetOrder_NoSymbolError)
    {
        EXPECT_EQ(get("/order?side=buy&type=limit&price=100&quantity=1"),
            R"({"error":"no symbol provided"})");
    }

    TEST_F(GatewayRESTTest, KnownSymbol_GetTickerPrice_ReturnsSymbol)
    {
        EXPECT_NE(get("/ticker/price?symbol=BTC").find(R"("symbol":"BTC")"), std::string::npos);
    }
}
