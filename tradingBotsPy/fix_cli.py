
import socket
import simplefix
import time
from datetime import datetime, timezone

# ==========================
# CONFIGURATION
# ==========================

SERVER_HOST = "127.0.0.1"  # Change this
SERVER_PORT = 9876

SENDER_COMP_ID = "CLIENT"
TARGET_COMP_ID = "SERVER"

SYMBOL = "BTC"
HEARTBEAT_INTERVAL = 40


class FixClient:

    def __init__(self):
        self.sock = None
        self.parser = simplefix.FixParser()

        self.out_seq = 1
        self.logged_on = False
        self.last_sent = time.monotonic()

    def send_message(self, msg_type, fields=None):

        msg = simplefix.FixMessage()

        msg.append_pair(8, "FIX.4.4")
        msg.append_pair(35, msg_type)
        msg.append_pair(49, SENDER_COMP_ID)
        msg.append_pair(56, TARGET_COMP_ID)
        msg.append_pair(34, self.out_seq)

        timestamp = datetime.now(timezone.utc).strftime(
            "%Y%m%d-%H:%M:%S.%f"
        )[:-3]

        msg.append_pair(52, timestamp)

        if fields:
            for tag, value in fields:
                msg.append_pair(tag, value)

        self.out_seq += 1

        self.sock.sendall(msg.encode())
        self.last_sent = time.monotonic()

        print("SENT:", msg_type)

    def send_logon(self):

        self.send_message("A", [
            (98, 0),
            (108, HEARTBEAT_INTERVAL)
        ])

    def send_market_data_request(self):

        fields = [
            (262, "MD001"),
            (263, 1),       # Snapshot + updates
            (264, 1),       # Market depth
            (265, 0),       # Full refresh
            (267, 1),       # One entry type
            (269, 2),       # Last trade
            (146, 1),       # One symbol
            (55, SYMBOL)
        ]

        self.send_message("V", fields)

        print(f"Subscribed to {SYMBOL}")

    def process_message(self, msg):

        msg_type = msg.get(35)

        print("RECEIVED:", msg_type)

        # Logon acknowledgement
        if msg_type == "A":

            print("FIX LOGON SUCCESSFUL")

            self.logged_on = True
            self.send_market_data_request()

        # Heartbeat
        elif msg_type == "0":
            print("Heartbeat received")

        # Test Request
        elif msg_type == "1":

            test_id = msg.get(112)

            self.send_message("0", [
                (112, test_id)
            ] if test_id else [])

        # Market Data Snapshot / Incremental Refresh
        elif msg_type in ("W", "X"):

            self.process_prices(msg)

        elif msg_type == "5":

            print("Server sent Logout")
            self.logged_on = False

    def process_prices(self, msg):

        count = max(msg.count(269), msg.count(270))

        for i in range(1, count + 1):

            entry_type = msg.get(269, i)
            price = msg.get(270, i)

            if entry_type == "2" and price is not None:

                symbol = msg.get(55) or SYMBOL

                print(
                    f"\n*** LAST PRICE: {symbol} = {price} ***\n"
                )

    def connect(self):

        print(f"Connecting to {SERVER_HOST}:{SERVER_PORT}")

        self.sock = socket.create_connection(
            (SERVER_HOST, SERVER_PORT),
            timeout=10
        )

        self.sock.settimeout(1)

        print("TCP connected")

        self.send_logon()

        while True:

            try:
                data = self.sock.recv(4096)

                if not data:
                    print("Server disconnected")
                    break

                self.parser.append_buffer(data)

                while True:

                    msg = self.parser.get_message()

                    if msg is None:
                        break

                    self.process_message(msg)

            except socket.timeout:
                pass

            # Send heartbeat if no outgoing messages recently
            if (
                self.logged_on
                and time.monotonic() - self.last_sent
                >= HEARTBEAT_INTERVAL
            ):
                self.send_message("0")

    def close(self):

        if self.sock:
            try:
                if self.logged_on:
                    self.send_message("5", [(58, "Client shutdown")])
            except Exception:
                pass

            self.sock.close()


if __name__ == "__main__":

    client = FixClient()

    try:
        client.connect()

    except KeyboardInterrupt:
        print("Stopping FIX client")

    except Exception as e:
        print("ERROR:", e)

    finally:
        client.close()
