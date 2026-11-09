import requests
import time
import random
import threading
from decimal import Decimal

BASE_URL = "http://127.0.0.1:33912"
SYMBOL = "BTCUSD"
# demo wallets from ExchangeCore/src/main.cpp
BASE_WALLET_ID = 2   # BTC
QUOTE_WALLET_ID = 1  # USD

LIMIT_ORDERS_PER_SEC = 5
LIMIT_QTY_MIN = 0.01
LIMIT_QTY_MAX = 0.05

MARKET_INTERVAL = 5
SHIFT_INTERVAL = 120
SUMMARY_INTERVAL = 30

price_shift = 0.0

# Order statistics
stats = {
    "limit": 0,
    "market": 0,
    "buy": 0,
    "sell": 0,
    "limit_qty": 0.0,
    "market_qty": 0.0,
}

stats_lock = threading.Lock()


# =========================
# API
# =========================

def get_price():
    r = requests.get(
        f"{BASE_URL}/ticker/price",
        params={"symbol": SYMBOL},
        timeout=5
    )
    r.raise_for_status()
    return r.json()["price"]


def get_exchange_info():
    r = requests.get(
        f"{BASE_URL}/ticker/exchangeInfo",
        params={"symbol": SYMBOL},
        timeout=5
    )
    r.raise_for_status()

    data = r.json()["symbols"][0]

    tick_size = None
    step_size = None

    for f in data["filters"]:
        if f["filterType"] == "PRICE_FILTER":
            tick_size = float(f["tickSize"])
        elif f["filterType"] == "LOT_SIZE":
            step_size = float(f["stepSize"])

    return tick_size, step_size


def send_order(side, order_type, quantity, price=None):
    params = {
        "symbol": SYMBOL,
        "side": side,
        "type": order_type,
        "quantity": quantity,
        "baseWalletId": BASE_WALLET_ID,
        "quoteWalletId": QUOTE_WALLET_ID
    }

    if order_type == "limit":
        params["price"] = price

    try:
        r = requests.get(
            f"{BASE_URL}/order",
            params=params,
            timeout=5
        )
        r.raise_for_status()

        # Update statistics only after a successful request
        with stats_lock:
            stats[order_type] += 1
            stats[side] += 1

            if order_type == "limit":
                stats["limit_qty"] += quantity
            else:
                stats["market_qty"] += quantity

        return r.json()

    except requests.exceptions.RequestException as e:
        print(f"Order error: {e}")
        return None


# =========================
# Helpers
# =========================

def round_to_step(value, step):
    value = Decimal(str(value))
    step = Decimal(str(step))

    return float((value // step) * step)


# =========================
# Price shift
# =========================

def shift_worker():
    global price_shift

    while True:
        direction = random.choice([-1, 1])
        shift = random.uniform(0.01, 0.02)

        price_shift = direction * shift

        direction_text = "UP" if direction > 0 else "DOWN"

        print()
        print("=" * 50)
        print("PRICE SHIFT")
        print(f"Direction : {direction_text}")
        print(f"Shift     : {price_price_shift(price_shift)}")
        print(f"New bias  : {price_shift:+.2%}")
        print("=" * 50)

        time.sleep(SHIFT_INTERVAL)


def price_price_shift(shift):
    return f"{shift:+.2%}"


# =========================
# Market orders
# =========================

def market_worker(step_size):
    while True:
        quantity = random.uniform(
            LIMIT_QTY_MIN,
            LIMIT_QTY_MAX
        ) * 2

        quantity = round_to_step(
            quantity,
            step_size
        )

        side = random.choice(["buy", "sell"])

        send_order(
            side=side,
            order_type="market",
            quantity=quantity
        )

        time.sleep(MARKET_INTERVAL)


# =========================
# Order summary
# =========================

def summary_worker():
    while True:
        time.sleep(SUMMARY_INTERVAL)

        with stats_lock:
            current = stats.copy()

        total_orders = (
            current["limit"] +
            current["market"]
        )

        total_qty = (
            current["limit_qty"] +
            current["market_qty"]
        )

        print()
        print("-" * 60)
        print("ORDER SUMMARY")
        print("-" * 60)
        print(f"Total orders : {total_orders}")
        print(f"  Limit      : {current['limit']}")
        print(f"  Market     : {current['market']}")
        print()
        print(f"Buy orders   : {current['buy']}")
        print(f"Sell orders  : {current['sell']}")
        print()
        print(f"Limit qty    : {current['limit_qty']:.6f}")
        print(f"Market qty   : {current['market_qty']:.6f}")
        print(f"Total qty    : {total_qty:.6f}")
        print()
        print(f"Current shift: {price_shift:+.2%}")
        print("-" * 60)


# =========================
# Main limit-order loop
# =========================

def main():
    tick_size, step_size = get_exchange_info()

    print(f"Tick size: {tick_size}")
    print(f"Step size: {step_size}")
    print(f"Starting {SYMBOL} trading bot...")
    print()

    threading.Thread(
        target=shift_worker,
        daemon=True
    ).start()

    threading.Thread(
        target=market_worker,
        args=(step_size,),
        daemon=True
    ).start()

    threading.Thread(
        target=summary_worker,
        daemon=True
    ).start()

    delay = 1.0 / LIMIT_ORDERS_PER_SEC
    
    last_price = 1000
    
    while True:
        try:

            # Apply current 1-2% directional shift
            base_price = last_price * (1 + price_shift)

            # Small random deviation: +/- 0.3%
            deviation = random.uniform(-0.003, 0.003)

            order_price = base_price * (1 + deviation)

            # Respect tick size
            order_price = round_to_step(
                order_price,
                tick_size
            )

            # Random limit quantity
            quantity = random.uniform(
                LIMIT_QTY_MIN,
                LIMIT_QTY_MAX
            )

            # Respect lot size
            quantity = round_to_step(
                quantity,
                step_size
            )

            side = random.choice(["buy", "sell"])

            send_order(
                side=side,
                order_type="limit",
                quantity=quantity,
                price=order_price
            )
            
            last_price = get_price()

        except Exception as e:
            print(f"Main loop error: {e}")

        time.sleep(delay)


if __name__ == "__main__":
    main()