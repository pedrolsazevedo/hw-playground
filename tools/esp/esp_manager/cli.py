"""
CLI for esp_manager. Every command logs to both the screen and a
date-prefixed log file (see tools/esp/README.md for the same convention
used elsewhere in this repo).
"""
import argparse
import sys
import threading
import time
from pathlib import Path

from . import core

LOG_DIR = Path(__file__).parent / "logs"


def _open_log(command):
    LOG_DIR.mkdir(parents=True, exist_ok=True)
    name = f"{time.strftime('%Y%m%d')}_esp_manager_{command}.log"
    return open(LOG_DIR / name, "a", buffering=1, encoding="utf-8")


def _tee(log_file):
    def callback(line):
        sys.stdout.write(line)
        sys.stdout.flush()
        log_file.write(line)
    return callback


def cmd_list_ports(args):
    ports = core.list_ports()
    if not ports:
        print("No serial ports found.")
        return
    for device, desc in ports:
        print(f"  {device}\t{desc}")


def cmd_device_info(args):
    info = core.device_info(args.port)
    if not info:
        print(f"No such port: {args.port}", file=sys.stderr)
        sys.exit(1)
    for key, value in info.items():
        print(f"  {key}: {value}")


def cmd_identify(args):
    with _open_log("identify") as log_file:
        info = core.identify(args.port, baud=args.baud, log_callback=_tee(log_file))
    if not info["success"]:
        print("Failed to identify board.", file=sys.stderr)
        sys.exit(1)
    print("\nSummary:")
    for key in ("chip_type", "features", "crystal", "usb_mode", "mac", "flash_size"):
        if key in info:
            print(f"  {key}: {info[key]}")


def cmd_read(args):
    with _open_log("read") as log_file:
        ok, _ = core.read_flash(args.port, args.out, args.offset, args.size,
                                 baud=args.baud, log_callback=_tee(log_file))
    if not ok:
        print("Read failed.", file=sys.stderr)
        sys.exit(1)
    print(f"\nSaved to {args.out}")


def cmd_write(args):
    with _open_log("write") as log_file:
        ok, _ = core.write_flash(args.port, args.file, args.offset,
                                  baud=args.baud, flash_mode=args.flash_mode,
                                  log_callback=_tee(log_file))
    if not ok:
        print("Write failed.", file=sys.stderr)
        sys.exit(1)
    print("\nFlash write complete.")


def cmd_erase(args):
    if not args.yes:
        confirm = input(f"This will ERASE ALL FLASH on {args.port}. Type 'erase' to confirm: ")
        if confirm.strip().lower() != "erase":
            print("Aborted.")
            return
    with _open_log("erase") as log_file:
        ok, _ = core.erase_flash(args.port, baud=args.baud, log_callback=_tee(log_file))
    if not ok:
        print("Erase failed.", file=sys.stderr)
        sys.exit(1)
    print("\nFlash erased.")


def cmd_monitor(args):
    stop_event = threading.Event()
    with _open_log("monitor") as log_file:
        try:
            core.monitor_serial(args.port, args.baud, _tee(log_file), stop_event)
        except KeyboardInterrupt:
            stop_event.set()
            print("\n[monitor] stopped (Ctrl+C)")


def build_parser():
    parser = argparse.ArgumentParser(prog="esp_manager", description="Manage ESP8266/ESP32 boards")
    sub = parser.add_subparsers(dest="command", required=True)

    sub.add_parser("list-ports", help="List available serial ports").set_defaults(func=cmd_list_ports)

    p = sub.add_parser("device-info", help="Show USB descriptor info for a port (works for any device, not just ESP)")
    p.add_argument("--port", required=True)
    p.set_defaults(func=cmd_device_info)

    p = sub.add_parser("identify", help="Detect chip type, MAC, and flash size")
    p.add_argument("--port", required=True)
    p.add_argument("--baud", type=int, default=None, help="Connection baud rate (default: esptool's own auto speed)")
    p.set_defaults(func=cmd_identify)

    p = sub.add_parser("read", help="Dump flash to a .bin file")
    p.add_argument("--port", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--offset", default="0x0")
    p.add_argument("--size", default="0x400000")
    p.add_argument("--baud", type=int, default=None, help="Connection baud rate (default: esptool's own auto speed)")
    p.set_defaults(func=cmd_read)

    p = sub.add_parser("write", help="Flash a .bin file to the board")
    p.add_argument("--port", required=True)
    p.add_argument("--file", required=True)
    p.add_argument("--offset", default="0x0")
    p.add_argument("--baud", type=int, default=None, help="Connection baud rate (default: esptool's own auto speed)")
    p.add_argument(
        "--flash-mode", choices=["keep", "qio", "qout", "dio", "dout"], default="keep",
        help="SPI flash mode to write into the image header (default: keep, i.e. don't override it)",
    )
    p.set_defaults(func=cmd_write)

    p = sub.add_parser("erase", help="Erase the entire flash (destructive)")
    p.add_argument("--port", required=True)
    p.add_argument("--yes", action="store_true", help="Skip the confirmation prompt")
    p.add_argument("--baud", type=int, default=None, help="Connection baud rate (default: esptool's own auto speed)")
    p.set_defaults(func=cmd_erase)

    p = sub.add_parser("monitor", help="Live serial monitor (Ctrl+C to stop)")
    p.add_argument("--port", required=True)
    p.add_argument("--baud", type=int, default=115200)
    p.set_defaults(func=cmd_monitor)

    return parser


def main(argv=None):
    parser = build_parser()
    args = parser.parse_args(argv)
    args.func(args)


if __name__ == "__main__":
    main()
