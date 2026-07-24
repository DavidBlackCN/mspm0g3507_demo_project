#!/usr/bin/env python3
"""MSPM0G3507 UART0 monitor and optional raw-command sender.

Examples:
    python Tools/serial_tool.py --list
    python Tools/serial_tool.py --port COM6
    python Tools/serial_tool.py --port COM6 --command "status"

The project UART0 default is 115200 8N1 on PA10/PA11. The current DAC demo
does not define a command protocol; --command is kept for demos that do.
"""

from __future__ import annotations

import argparse
import re
import sys
import time
from typing import Iterable

try:
    import serial
    from serial.tools import list_ports
except ImportError as exc:
    raise SystemExit("Missing pyserial. Install it with: python -m pip install pyserial") from exc


DEFAULT_BAUDRATE = 115200
READ_TIMEOUT_S = 0.05
VALID_RESULT_RE = re.compile(
    rb"RESULT\s+id=\d+\s+valid=1[^\r\n]*\s+flags=0x0000[^\r\n]*\r?\n")


def print_ports() -> None:
    ports = sorted(list_ports.comports(), key=lambda item: item.device)
    if not ports:
        print("No serial ports found. Check the USB-TTL/CH340 connection and driver.")
        return
    for port in ports:
        print(f"{port.device:<8} {port.description or 'Unknown device'}  {port.hwid or ''}")


def receive_for(port: serial.Serial, duration_s: float) -> bytes:
    deadline = time.monotonic() + duration_s
    received = bytearray()
    while time.monotonic() < deadline:
        data = port.read(port.in_waiting or 1)
        if data:
            received.extend(data)
            # Keep raw UART diagnostics observable on Windows consoles whose
            # legacy code page cannot encode UTF-8 replacement characters.
            sys.stdout.buffer.write(data)
            sys.stdout.buffer.flush()
    return bytes(received)


def send_command(port: serial.Serial, command: str, response_wait_s: float) -> bytes:
    payload = command.encode("utf-8") + b"\r\n"
    print(f">>> {command}")
    port.write(payload)
    port.flush()
    return receive_for(port, response_wait_s)


def send_command_wait_valid_result(port: serial.Serial, command: str,
                                   timeout_s: float) -> tuple[bytes, bool]:
    """Send one command and wait until the MCU publishes a valid THD result."""
    payload = command.encode("utf-8") + b"\r\n"
    print(f">>> {command}")
    port.write(payload)
    port.flush()

    deadline = time.monotonic() + timeout_s
    received = bytearray()
    while time.monotonic() < deadline:
        data = port.read(port.in_waiting or 1)
        if data:
            received.extend(data)
            sys.stdout.buffer.write(data)
            sys.stdout.buffer.flush()
            if VALID_RESULT_RE.search(received):
                print("WAIT_RESULT valid=1 flags=0x0000")
                return bytes(received), True
    print("WAIT_RESULT timeout", file=sys.stderr)
    return bytes(received), False


def run_interactive(port: serial.Serial, response_wait_s: float) -> None:
    print("Interactive mode: enter a raw line to transmit; enter quit or press Ctrl+C to exit.")
    while True:
        try:
            command = input(">>> ").strip()
        except EOFError:
            print()
            return
        if command.lower() in {"quit", "exit"}:
            return
        if command:
            send_command(port, command, response_wait_s)


def parse_args(argv: Iterable[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="MSPM0G3507 UART0 (115200 8N1) monitor")
    parser.add_argument("--list", action="store_true", help="List available serial ports and exit")
    parser.add_argument("--port", help="Serial port, for example COM6")
    parser.add_argument("--baudrate", type=int, default=DEFAULT_BAUDRATE,
                        help=f"Baud rate (default: {DEFAULT_BAUDRATE})")
    parser.add_argument("--command", action="append", help="Raw line to transmit; repeatable")
    parser.add_argument("--boot-wait", type=float, default=0.5,
                        help="Seconds to monitor immediately after opening (default: 0.5)")
    parser.add_argument("--response-wait", type=float, default=1.0,
                        help="Seconds to monitor after each command (default: 1.0)")
    parser.add_argument("--wait-valid-result", action="store_true",
                        help="Wait for RESULT valid=1 with flags=0x0000 after each command")
    parser.add_argument("--result-timeout", type=float, default=10.0,
                        help="Maximum seconds for --wait-valid-result (default: 10.0)")
    return parser.parse_args(argv)


def main(argv: Iterable[str] | None = None) -> int:
    args = parse_args(sys.argv[1:] if argv is None else argv)
    if args.list:
        print_ports()
        return 0
    if not args.port:
        print("--port is required; run with --list to find it.", file=sys.stderr)
        return 2

    try:
        with serial.Serial(port=args.port, baudrate=args.baudrate,
                           bytesize=serial.EIGHTBITS, parity=serial.PARITY_NONE,
                           stopbits=serial.STOPBITS_ONE, timeout=READ_TIMEOUT_S,
                           xonxoff=False, rtscts=False, dsrdtr=False) as port:
            port.dtr = False
            port.rts = False
            print(f"Opened {port.port}, {port.baudrate} 8N1")
            if args.boot_wait > 0.0:
                receive_for(port, args.boot_wait)
            if args.command:
                for command in args.command:
                    if args.wait_valid_result:
                        _, valid = send_command_wait_valid_result(
                            port, command, args.result_timeout)
                        if not valid:
                            return 1
                    else:
                        send_command(port, command, args.response_wait)
            else:
                run_interactive(port, args.response_wait)
    except serial.SerialException as exc:
        print(f"Cannot open {args.port}: {exc}", file=sys.stderr)
        return 2
    except KeyboardInterrupt:
        print("\nExited.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
