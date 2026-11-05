# AGENTS.md

Instructions for AI coding agents (Claude Code, Codex, Copilot, Cursor, Gemini...) and for
human contributors. More specific `AGENTS.md` files in subfolders (e.g.
`DesktopClient/AGENTS.md`) add rules for that folder. Where they disagree, the more specific
file wins.

## Project overview

LimitsFlow is a small stock exchange written for **learning**: exchange internals, finance
protocols (FIX 4.4, REST market-data APIs, L1/L2/L3 data) and Qt/QML. It is shared by
several developers on Windows, macOS and Linux.

- Language: C++20. Build system: CMake. Tests: GoogleTest/GMock.
- UI: Qt6/QML. Test clients: Python.

## Working agreement (most important)

This is a learning project. Understanding matters more than delivery speed.

- **Explain the concept first.** Before implementing anything domain-specific (an order type,
  a FIX message, a market-data feed, a memory-ordering trick), explain briefly how real
  exchanges do it and why. Then propose the change.
- **Keep changes small**, one concept per change, so the diff is easy to read and learn from.
  If a task needs several steps, propose the steps and do them one at a time.
- Don't refactor or "clean up" code unrelated to the task. Mention it instead.
- Write comments that explain *why*, including a short note on the finance or concurrency concept when it isn't obvious.
- When unsure about a design decision (threading, API shape, protocol semantics), ask rather than guess.
- Report results honestly: if a build or test fails, show the output. Don't claim something works without running it.

## Repository layout

- `ExchangeCore/`: the server. CMake targets: `ExchangeCoreLib` (library), `ExchangeCore` (executable),
  `ExchangeCoreTests` (GoogleTest), `Benchmarks` (executable for testing performance and latency).
  - `include/`, `src/`: hot-path classes are header-only (`OrdersMatcherArray.h`,
    `OrdersPool.h`, `PriceIndexTracker.h`, `SpscRingBuffer.h`).
  - `tests/`, `benchmarks/`
  - `config/`: auxiliary files with default settings, copied to the build folder.
- `DesktopClient/`: Qt6/QML client. Optional build.
- `tradingBotsPy/`: Python test clients.
- `external/`: git submodules and third-parties (googletest, cpp-httplib, nlohmann/json, quickfix...).
- `doc/`: architecture documentation and other docs.

## Setup, build and test

The code must build on **MSVC (Windows)**, **GCC/Clang (macOS)** and **GCC/Clang (Linux)**.

```bash
git submodule update --init --recursive
cmake -S . -B build                                  # add -DBUILD_DESKTOP_CLIENT=ON -DCMAKE_PREFIX_PATH=<Qt path> for the UI
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

- Binaries go to `build/out/` (on MSVC with an extra `Debug/` or `Release/` subfolder).
  Run `Benchmarks` from a `Release` build.
- Run one test: `ExchangeCoreTests --gtest_filter=*OrdersMatcher*`.
- New source, header or test files must be added to the explicit lists in the module's
  `CMakeLists.txt`. There are no wildcard patterns.
- Don't use platform-specific APIs without a portable fallback, and never hard-code
  machine-specific paths.

## Domain rules

- **Prices and quantities are scaled `int64_t` in the core. Never use `double`.**
  `priceScale = 1 / tickSize` and `quantityScale = 1 / lotStep`, per ticker, in
  `TickerContext`. Convert at the gateway boundary only
  (`TickerContext::convertStrFloatNumToScaledInt`). Convert back to decimal only for output.
- Price-time priority: FIFO within a price level. Trades execute at the **maker's** price.
- A market order that finds no liquidity is dropped. Its remainder is never booked.

## Roadmap (where the project is heading)

Both REST and FIX should eventually give clients the same capabilities:

| Capability            | REST (current / planned)       | FIX 4.4                                                        |
|-----------------------|--------------------------------|----------------------------------------------------------------|
| Submit order          | `GET /order` (exists)          | `NewOrderSingle (35=D)` → `ExecutionReport (35=8)`             |
| Cancel order          | planned                        | `OrderCancelRequest (35=F)`                                    |
| Get my orders         | planned (needs users)          | `OrderStatusRequest (35=H)` / `OrderMassStatusRequest (35=AF)` |
| Get order book        | planned                        | `MarketDataRequest (35=V)` → `MarketDataSnapshotFullRefresh (35=W)` |
| Order book updates    | planned (WebSocket/streaming)  | `MarketDataIncrementalRefresh (35=X)`                          |
| Last price            | `GET /ticker/price` (exists)   | Market data with `MDEntryType (269)=2` (Trade)                 |
| Symbol info           | `GET /ticker/exchangeInfo`     | `SecurityDefinition`/`SecurityList` (later)                    |

Planned: **users**, each with a **vault** (balances) on the server. That brings pre-trade
balance checks, settlement on each trade, and mapping a FIX session (`SenderCompID`) or
`Account (1)` to a user.

## Hot-path rules (matcher, ring buffer, ticker thread)

- Cache-friendly code is preferred.
- No locks, exceptions, `iostream` or virtual calls per order.
- Keep cache-line alignment (`alignas(hardware_destructive_interference_size)`).
- Comment every non-relaxed `memory_order` with the reason it is needed.
- Measure performance changes with `Benchmarks` in a **Release** build and report before
  and after numbers. Don't claim a speed-up without measuring it.

## Testing

- Every behaviour change needs a test. For learning, write or show the failing test first.
- Matcher behaviour tests are **typed tests** that run against both `OrdersMatcher` and
  `OrdersMatcherArray`. A new matching feature must be implemented in **both**.
- Test names: `Scenario_Action_ExpectedResult`.
- Bug fixes start with a test that reproduces the bug.

## Code style

- All C++ files are formatted with `clang-format` using the repo's `.clang-format`
  (4 spaces, Allman braces, `Type* ptr`). **Format whole files, not only the changed lines.**
  Example: `clang-format -i ExchangeCore/src/TickerEngine.cpp`.
  Put formatting-only changes in a separate commit from logic changes, so reviews stay readable.
- Classes and structs `PascalCase`. Methods and variables `camelCase`. Private members
  `_camelCase`. Constants `camelCase`. Enums are `enum class`.
- Use explicit fixed-width integers (`uint32_t`, `int64_t`). Avoid `size_t` in core types.
- Use `#pragma once`. Put the file's own header first, then project headers, then
  third-party, then std, each group sorted.
- No configuration values (IPs, ports, symbols, credentials, paths) hard-coded in logic.
  Put them in config files or constants at one obvious place.

## Git workflow

- Branch names: `feature/<name>`, `bugfix/<name>` or `release/<name>`.
  `<name>` uses only lowercase letters, digits and `-`. **No `_`, no `.`, no spaces**
  (replace spaces with `-`). Examples: `feature/order-book-snapshot`, `bugfix/rest-order-id-race`,
  `release/1-0-0`. Pattern: `^(feature|bugfix|release)/[a-z0-9]+(-[a-z0-9]+)*$`.
- Never push to `main` directly. `main` changes only through pull requests.
- Commit messages: a short summary line in the imperative mood ("add order cancel to FIX
  gateway"), plus a body explaining *why* when it isn't obvious.
- Before a commit or PR, check that it builds, tests pass and changed files are formatted.

## Boundaries for agents

- **Always:** build and run the tests after a change; follow the rules in this file; keep
  the diff focused on the task.
- **Ask first:** adding a dependency or submodule; changing the threading model, public
  interfaces, protocols or ports; deleting files; large refactors.
- **Never:** edit files under `external/`; commit secrets, credentials or machine-specific
  paths; commit or push unless asked; force-push; skip hooks (`--no-verify`); push a branch
  whose name breaks the naming rule.
