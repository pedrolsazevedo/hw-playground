"""
Core board operations, shared by the CLI and GUI. Wraps the `esptool` CLI as
a subprocess (same proven approach used throughout this repo's other
scripts) rather than esptool's internal Python API, which is less stable
across versions.

Cross-platform: port listing and process invocation both work unchanged on
Windows and Linux.
"""
import re
import subprocess
import sys
import time

import serial
import serial.tools.list_ports


def list_ports():
    """Return [(device, description), ...] for USB serial ports only.

    Filters out built-in, non-USB ports (e.g. Windows' motherboard COM1)
    that will never have an ESP board on them — real USB devices report a
    VID, built-in ports don't, so that's a reliable cross-platform filter.
    """
    return [
        (p.device, p.description)
        for p in serial.tools.list_ports.comports()
        if p.vid is not None
    ]


def device_info(port):
    """Return USB descriptor info for a port: manufacturer, product, serial
    number, VID:PID, etc. Protocol-agnostic — works for any USB serial
    device (ESP boards, TI XDS110 debug probes, anything else), since this
    is OS/USB-level info rather than a chip-specific query like identify()."""
    for p in serial.tools.list_ports.comports():
        if p.device == port:
            return {
                "device": p.device,
                "description": p.description,
                "manufacturer": p.manufacturer or "-",
                "product": p.product or "-",
                "serial_number": p.serial_number or "-",
                "vid_pid": f"{p.vid:04X}:{p.pid:04X}" if p.vid is not None else "-",
                "hwid": p.hwid or "-",
                "location": p.location or "-",
            }
    return None


def _run_esptool(args, log_callback=None):
    """Run `python -m esptool <args>`, streaming each output line to
    log_callback (if given) as it arrives. Returns (returncode, full_output)."""
    cmd = [sys.executable, "-m", "esptool"] + args
    proc = subprocess.Popen(
        cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        text=True, bufsize=1, universal_newlines=True,
    )
    lines = []
    for line in proc.stdout:
        lines.append(line)
        if log_callback:
            log_callback(line)
    proc.wait()
    return proc.returncode, "".join(lines)


def _global_args(port, baud=None):
    """--port/--baud are global esptool options and must come before the
    subcommand name. baud=None omits the flag, letting esptool pick its own
    default connection speed."""
    args = ["--port", port]
    if baud:
        args += ["--baud", str(baud)]
    return args


def identify(port, baud=None, log_callback=None):
    """Query chip type, features, MAC, and flash size. Read-only, safe."""
    code, output = _run_esptool(_global_args(port, baud) + ["flash-id"], log_callback)
    info = {"success": code == 0, "raw": output}
    patterns = {
        "chip_type": r"Chip type:\s+(.+)",
        "features": r"Features:\s+(.+)",
        "crystal": r"Crystal frequency:\s+(.+)",
        "mac": r"MAC:\s+(.+)",
        "flash_size": r"Detected flash size:\s+(.+)",
        "usb_mode": r"USB mode:\s+(.+)",
    }
    for key, pattern in patterns.items():
        m = re.search(pattern, output)
        if m:
            info[key] = m.group(1).strip()
    return info


def read_flash(port, out_file, offset="0x0", size="0x400000", baud=None, log_callback=None):
    """Dump flash contents to a local .bin file."""
    code, output = _run_esptool(
        _global_args(port, baud) + ["read-flash", offset, size, out_file], log_callback
    )
    return code == 0, output


def write_flash(port, bin_file, offset="0x0", baud=None, flash_mode=None, log_callback=None):
    """Flash a .bin file to the board. flash_mode is one of esptool's
    write-flash SPI modes (keep/qio/qout/dio/dout); None/"keep" leaves
    whatever mode is already in the image's header untouched."""
    args = _global_args(port, baud) + ["write-flash"]
    if flash_mode and flash_mode != "keep":
        args += ["--flash-mode", flash_mode]
    args += [offset, bin_file]
    code, output = _run_esptool(args, log_callback)
    return code == 0, output


def erase_flash(port, baud=None, log_callback=None):
    """Erase the entire flash. Destructive — callers must confirm with the
    user before calling this."""
    code, output = _run_esptool(_global_args(port, baud) + ["erase-flash"], log_callback)
    return code == 0, output


def _timestamp_prefix():
    now = time.time()
    return f"[{time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(now))}.{int(now % 1 * 1000):03d}] "


def monitor_serial(port, baud, log_callback, stop_event):
    """Stream serial output live until stop_event is set. Mirrors
    serial_monitor.py: DTR/RTS reset on connect, timestamped lines,
    auto-reconnect on transient port errors. Blocks the calling thread
    until stop_event is set (or an unrecoverable error occurs) — callers
    that need this non-blocking (e.g. a GUI) should run it in a thread."""
    ser = None
    try:
        while not stop_event.is_set():
            try:
                ser = serial.Serial(port, baud, timeout=0.2)
                ser.dtr = False
                ser.rts = True
                time.sleep(0.1)
                ser.rts = False
                time.sleep(0.1)
                while not stop_event.is_set():
                    line = ser.readline()
                    if line:
                        log_callback(_timestamp_prefix() + line.decode(errors="replace"))
            except serial.SerialException as e:
                log_callback(f"\n[monitor] port error ({e}), reconnecting...\n")
                time.sleep(1)
            finally:
                if ser is not None and ser.is_open:
                    ser.close()
    finally:
        if ser is not None and ser.is_open:
            ser.close()
