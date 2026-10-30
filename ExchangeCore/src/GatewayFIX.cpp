#include "GatewayFIX.h"

#include <quickfix/Application.h>
#include <quickfix/MessageCracker.h>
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

class GatewayFIX::Impl final : public FIX::Application,
    public FIX::MessageCracker
{
public:

    Impl(ITickersStorage& tickersStorage)
        : tickers(tickersStorage)
    {
    }

    ~Impl() override
    {
        stop();
    }
    void start(int port);

    void stop();


private:

    ITickersStorage& tickers;

    // FIX::Application callbacks

    void onCreate(const FIX::SessionID& sessionID) override
    {
        std::cout << "FIX session created: "
            << sessionID.toString() << '\n';
    }

    void onLogon(const FIX::SessionID& sessionID) override
    {
        std::cout << "FIX client logged in: "
            << sessionID.toString() << '\n';
    }

    void onLogout(const FIX::SessionID& sessionID) override
    {
        std::cout << "FIX client logged out: "
            << sessionID.toString() << '\n';
    }

    void toAdmin(FIX::Message&,
        const FIX::SessionID&
    ) override
    {
    }

    void toApp(
        FIX::Message&,
        const FIX::SessionID&
    ) override
    {
    }

    void fromAdmin(
        const FIX::Message&,
        const FIX::SessionID&
    ) override
    {
    }

    void fromApp(
        const FIX::Message& message,
        const FIX::SessionID& sessionID
    ) override
    {
        crack(message, sessionID);
    }

    // FIX 4.4 NewOrderSingle handler

    void onMessage(
        const FIX44::NewOrderSingle& message,
        const FIX::SessionID& sessionID
    ) override
    {
        FIX::ClOrdID clOrdID;
        FIX::Symbol symbol;
        FIX::Side side;
        FIX::OrderQty quantity;
        FIX::OrdType orderType;

        message.get(clOrdID);
        message.get(symbol);
        message.get(side);
        message.get(quantity);
        message.get(orderType);

        std::cout
            << "Received FIX order:"
            << " ClOrdID=" << clOrdID.getValue()
            << " Symbol=" << symbol.getValue()
            << " Side=" << side.getValue()
            << " Quantity=" << quantity.getValue()
            << " OrdType=" << orderType.getValue()
            << '\n';

        // TODO:
        // Convert this FIX message into internal order command
        // and submit it to the matching engine's command queue.

        // Until matching-engine integration is implemented,
        // explicitly reject the order rather than pretending it was accepted.
        rejectOrder(
            clOrdID,
            symbol,
            side,
            quantity,
            sessionID
        );
    }

    void rejectOrder(
        const FIX::ClOrdID& clOrdID,
        const FIX::Symbol& symbol,
        const FIX::Side& side,
        const FIX::OrderQty& quantity,
        const FIX::SessionID& sessionID
    )
    {
        const std::string clientOrderID = clOrdID.getValue();

        FIX44::ExecutionReport report(
            FIX::OrderID("REJ-" + clientOrderID),
            FIX::ExecID("EXEC-" + clientOrderID),
            FIX::ExecType(FIX::ExecType_REJECTED),
            FIX::OrdStatus(FIX::OrdStatus_REJECTED),
            side, FIX::LeavesQty(0), FIX::CumQty(0), FIX::AvgPx(0)
        );

        report.set(FIX::ClOrdID(clOrdID.getValue()));
        report.set(FIX::Symbol(symbol.getValue()));
        report.set(FIX::OrderQty(quantity.getValue()));
        report.set(FIX::TransactTime(FIX::UtcTimeStamp::now()));
        report.set(FIX::Text("Matching engine integration not implemented"));

        FIX::Session::sendToTarget(report, sessionID);
    }

private:
    std::unique_ptr<FIX::SessionSettings> _settings;
    std::unique_ptr<FIX::FileStoreFactory> _storeFactory;
    std::unique_ptr<FIX::FileLogFactory> _logFactory;
    std::unique_ptr<FIX::SocketAcceptor> _acceptor;
};

GatewayFIX::GatewayFIX(ITickersStorage& tickersStorage)
    : _impl(std::make_unique<Impl>(tickersStorage))
{
}

GatewayFIX::~GatewayFIX() = default;

void GatewayFIX::start(int port)
{
    _impl->start(port);
}

void GatewayFIX::stop()
{
    _impl->stop();
}

inline void GatewayFIX::Impl::start(int port)
{
    if (_acceptor)
        return;

    FIX::Dictionary defaults;

    defaults.setString("ConnectionType", "acceptor");
    defaults.setString("BeginString", "FIX.4.4");
    defaults.setString("SenderCompID", "EXCHANGE");
    defaults.setString("TargetCompID", "CLIENT");

    defaults.setString("SocketAcceptPort", std::to_string(port));
    defaults.setString("HeartBtInt", "30");

    defaults.setString("FileStorePath", "store/fix");
    defaults.setString("FileLogPath", "logs/fix");

    // TODO configure this file copying into build directory
    //defaults.setString("UseDataDictionary", "Y");
    //defaults.setString("DataDictionary", "external/quickfix/spec/FIX44.xml");

    defaults.setString("ResetOnLogon", "Y");

    _settings = std::make_unique<FIX::SessionSettings>();

    FIX::SessionID sessionID(
        FIX::BeginString("FIX.4.4"),
        FIX::SenderCompID("EXCHANGE"),
        FIX::TargetCompID("CLIENT")
    );

    _settings->set(sessionID, defaults);

    _storeFactory =
        std::make_unique<FIX::FileStoreFactory>(*_settings);

    _logFactory =
        std::make_unique<FIX::FileLogFactory>(*_settings);

    _acceptor = std::make_unique<FIX::SocketAcceptor>(
        *this,
        *_storeFactory,
        *_settings,
        *_logFactory
    );

    _acceptor->start();

    std::cout << "FIX gateway listening on port " << port << '\n';
}

inline void GatewayFIX::Impl::stop()
{
    if (_acceptor)
    {
        _acceptor->stop();
        _acceptor.reset();
    }

    _logFactory.reset();
    _storeFactory.reset();
    _settings.reset();
}
