# DesktopClient (Qt6 / QML)

An exchange UI: an order panel (limit/market, buy/sell) and a candlestick chart of
the last price. It talks to `ExchangeCore` over the REST or FIX API.

When you introduce a Qt concept (property bindings, models, signals and slots, `Q_INVOKABLE`, threading), explain it briefly.

## Structure

- `src/main.cpp`: creates the models and API connections, and exposes the models to QML as context properties.
- `include/models/`, `src/models/`: `QObject` models. `MarketDataModel` holds the last price and order placement.

## Rules

- The Qt installation path is different on each machine. Pass it at configure time
  (`-DCMAKE_PREFIX_PATH=<Qt path>`) and never commit it.
- A new QML file must be added to **both** `res/qml.qrc` and `DESKTOP_RESOURCES` in `CMakeLists.txt`. New C++ files go into `DESKTOP_SOURCES` or `DESKTOP_HEADERS`.
- Keep the business logic (price formatting, decimal conversion) in C++ models. QML is for layout and bindings.
- Keep the existing dark theme colours. Reuse `Panel.qml` for new panels.
- The UI must work on Windows, macOS and Linux.
- API settings like IP or port numbers, users setting, secrets, default symbols to show should not be hardcoded but configurable.
