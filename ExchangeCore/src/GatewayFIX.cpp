#include "GatewayFIX.h"
#include "IDGenerator.h"

#include <quickfix/Application.h>
#include <quickfix/Session.h>
#include <quickfix/SessionSettings.h>
#include <quickfix/SocketAcceptor.h>
#include <quickfix/FileStore.h>
#include <quickfix/FileLog.h>

#include <quickfix/fix44/NewOrderSingle.h>
#include <quickfix/fix44/ExecutionReport.h>

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

struct GatewayFIX::Impl final : public FIX::Application
{

    Impl(TickersStorage& tickersStorage, IDGenerator& ids, std::string fixConfigFile)
        : tickers(tickersStorage)
        , orderIds(ids)
        , settings(std::move(fixConfigFile))
    {
    }

    ~Impl() override
    {
        stop();
    }
    void start();

    void stop();

    TickersStorage& tickers;
    IDGenerator& orderIds; // used when NewOrderSingle handling is added
    FIX::SessionSettings settings;
    FIX::FileStoreFactory storeFactory = FIX::FileStoreFactory(settings);
    FIX::FileLogFactory logFactory = FIX::FileLogFactory(settings);
    FIX::SocketAcceptor acceptor = FIX::SocketAcceptor(*this, storeFactory, settings, logFactory);


    // FIX::Application callbacks

    void onCreate(const FIX::SessionID& id) override
    {
        std::cout << "[SESSION CREATED] " << id << '\n';
    }

    void onLogon(const FIX::SessionID& id) override
    {
        std::cout << "[LOGON] " << id << '\n';
    }

    void onLogout(const FIX::SessionID& id) override
    {
        std::cout << "[LOGOUT] " << id << '\n';
    }

    void toAdmin(FIX::Message&, const FIX::SessionID&) override
    {}
    void fromAdmin(const FIX::Message&, const FIX::SessionID&) override
    {
    }

    void toApp(FIX::Message&, const FIX::SessionID&) override
    {}

    void fromApp(const FIX::Message& message, const FIX::SessionID& id) override
    {
        std::cout << "[APPLICATION MESSAGE] "
            << id << '\n'
            << message.toString() << '\n';
    }
};

GatewayFIX::GatewayFIX(TickersStorage& tickersStorage, IDGenerator& orderIds, std::string fixConfigFile)
    : _impl(std::make_unique<Impl>(tickersStorage, orderIds, std::move(fixConfigFile)))
{
}

GatewayFIX::~GatewayFIX() = default;

void GatewayFIX::start()
{
    _impl->start();
}

void GatewayFIX::stop()
{
    _impl->stop();
}

inline void GatewayFIX::Impl::start()
{
    acceptor.start();

    std::cout << "FIX ACCEPTOR RUNNING on port " << settings.get().getInt("SocketAcceptPort");
}

inline void GatewayFIX::Impl::stop()
{
    acceptor.stop();
}
