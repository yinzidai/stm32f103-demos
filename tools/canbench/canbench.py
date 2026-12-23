#!/usr/bin/env python3
"""canbench - small CAN bench tool for the STM32F103 demos.

Two jobs share one bus:

  * print every frame that arrives, with a timestamp and a direction
  * send a frame from the keyboard while the traffic keeps scrolling

The receive side runs in a worker thread, so typing never blocks the view.
Developed against a CANable V2.0 running the slcan firmware.

Commands at the prompt:

  send 123 1122334455667788    send a standard frame, ID and data in hex
  send 123                     send a frame without payload
  stats                        frames sent and received so far
  quit                         leave
"""

import argparse
import sys
import threading
import time

import can


class CanBench:
    """Send and watch one CAN bus."""

    def __init__(self, bus: can.BusABC, extended: bool = False) -> None:
        self._bus = bus
        self._extended = extended
        self._print_lock = threading.Lock()
        self._running = False
        self._worker = None
        self.tx_count = 0
        self.rx_count = 0

    def start(self) -> None:
        """Start the receive thread."""
        self._running = True
        self._worker = threading.Thread(target=self._receive_loop, daemon=True)
        self._worker.start()

    def stop(self) -> None:
        """Ask the receive thread to leave and wait for it."""
        self._running = False
        if self._worker is not None:
            self._worker.join(timeout=1.0)
            self._worker = None

    def send(self, arb_id: int, data: bytes) -> None:
        """Queue one frame and report it like a received one."""
        msg = can.Message(arbitration_id=arb_id, data=data,
                          is_extended_id=self._extended)
        self._bus.send(msg, timeout=0.5)
        self.tx_count += 1
        self._report("TX", msg)

    def _receive_loop(self) -> None:
        while self._running:
            msg = self._bus.recv(timeout=0.1)
            if msg is None:
                continue
            self.rx_count += 1
            self._report("RX", msg)

    def _report(self, direction: str, msg: can.Message) -> None:
        # A freshly built message carries timestamp 0.0 until the bus sends it
        stamp = msg.timestamp if msg.timestamp else time.time()
        millis = int((stamp % 1.0) * 1000)
        clock = time.strftime("%H:%M:%S", time.localtime(stamp))
        payload = " ".join(f"{value:02X}" for value in msg.data)
        line = (f"[{clock}.{millis:03d}] {direction} "
                f"{msg.arbitration_id:03X}  {msg.dlc}  {payload}")
        with self._print_lock:
            print(line, flush=True)


def parse_id(text: str) -> int:
    """Read an identifier, hex with or without the 0x prefix."""
    return int(text, 16)


def parse_payload(text: str) -> bytes:
    """Read a payload, hex digits with optional spaces."""
    compact = text.replace(" ", "").replace(",", "")
    if len(compact) % 2 != 0:
        raise ValueError("payload needs an even number of hex digits")
    return bytes.fromhex(compact)


def run_prompt(bench: CanBench) -> None:
    """Read commands until quit or Ctrl+C."""
    print("canbench ready, type 'quit' to leave", flush=True)
    while True:
        try:
            line = input(">> ").strip()
        except (EOFError, KeyboardInterrupt):
            print(flush=True)
            return
        if not line:
            continue

        parts = line.split(maxsplit=2)
        command = parts[0].lower()

        if command in ("quit", "exit", "q"):
            return

        if command == "stats":
            print(f"tx {bench.tx_count}  rx {bench.rx_count}", flush=True)
            continue

        if command in ("send", "s"):
            if len(parts) < 2:
                print("usage: send <id> [hex data]", flush=True)
                continue
            try:
                arb_id = parse_id(parts[1])
                payload = parse_payload(parts[2]) if len(parts) > 2 else b""
                bench.send(arb_id, payload)
            except (ValueError, can.CanError) as exc:
                print(f"error: {exc}", flush=True)
            continue

        print(f"unknown command: {command}", flush=True)


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(
        prog="canbench",
        description="Send and watch CAN frames on a CANable in slcan mode.")
    parser.add_argument("--port", default="COM6",
                        help="serial port of the adapter (default: COM6)")
    parser.add_argument("--bitrate", type=int, default=500000,
                        help="CAN bitrate in bit/s (default: 500000)")
    parser.add_argument("--ext", action="store_true",
                        help="use 29 bit identifiers")
    parser.add_argument("--send", metavar="ID[:HEXDATA]",
                        help="send one frame and exit, e.g. 123:11223344")
    args = parser.parse_args(argv)

    try:
        bus = can.interface.Bus(interface="slcan", channel=args.port,
                                bitrate=args.bitrate)
    except (can.CanError, OSError) as exc:
        print(f"cannot open {args.port}: {exc}", file=sys.stderr)
        return 1

    bench = CanBench(bus, extended=args.ext)

    if args.send is not None:
        try:
            head, _, tail = args.send.partition(":")
            bench.send(parse_id(head), parse_payload(tail) if tail else b"")
        except (ValueError, can.CanError) as exc:
            print(f"error: {exc}", file=sys.stderr)
            bus.shutdown()
            return 1
        time.sleep(0.2)          # let the adapter push the frame out
        bus.shutdown()
        return 0

    bench.start()
    try:
        run_prompt(bench)
    finally:
        bench.stop()
        bus.shutdown()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
