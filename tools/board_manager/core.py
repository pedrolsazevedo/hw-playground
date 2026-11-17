"""
Core board operations, shared by the CLI and GUI. Wraps the `esptool` CLI as
a subprocess (same proven approach used throughout this repo's other
scripts) rather than esptool's internal Python API, which is less stable
across versions. SWD/debug-probe operations (swd_*) wrap OpenOCD the same
way, one-shot per command rather than a live GDB-attached session.

Cross-platform: port listing and process invocation both work unchanged on
Windows and Linux.
"""
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.request
import webbrowser
import zipfile
from pathlib import Path

import serial
import serial.tools.list_ports

# Known non-ESP USB devices this toolbox has run into, keyed by VID:PID.
# Windows' generic USB-serial class driver often reports unhelpful
# descriptor fields for these (e.g. manufacturer="Microsoft", product="-")
# since it isn't using a vendor driver, so the VID:PID is the only reliable
# way to recognize them -- device_info() below adds a "known_as" field
# when there's a match. Confirmed from real hardware, not guessed:
# 2E8A:000C from this session's own device-info output; 0451:BEF3 from
# this tool's own logs/20260918_esp_manager_gui_device_info.log (filed
# before the esp_manager -> board_manager rename).
KNOWN_DEVICES = {
    "2E8A:000C": "Raspberry Pi Debug Probe (CMSIS-DAP + UART)",
    "0451:BEF3": "TI XDS110 Embed with CMSIS-DAP",
}


def list_ports():
    """Return [(device, description), ...] for USB serial ports only.

    Filters out built-in, non-USB ports (e.g. Windows' motherboard COM1)
    that will never have an ESP board on them — real USB devices report a
    VID, built-in ports don't, so that's a reliable cross-platform filter.
    """
    result = []
    for p in serial.tools.list_ports.comports():
        if p.vid is None:
            continue
        vid_pid = f"{p.vid:04X}:{p.pid:04X}"
        known_as = KNOWN_DEVICES.get(vid_pid)
        description = f"{p.description} [{known_as}]" if known_as else p.description
        result.append((p.device, description))
    return result


def device_info(port):
    """Return USB descriptor info for a port: manufacturer, product, serial
    number, VID:PID, etc. Protocol-agnostic — works for any USB serial
    device (ESP boards, TI XDS110 debug probes, anything else), since this
    is OS/USB-level info rather than a chip-specific query like identify()."""
    for p in serial.tools.list_ports.comports():
        if p.device == port:
            vid_pid = f"{p.vid:04X}:{p.pid:04X}" if p.vid is not None else "-"
            info = {
                "device": p.device,
                "description": p.description,
                "manufacturer": p.manufacturer or "-",
                "product": p.product or "-",
                "serial_number": p.serial_number or "-",
                "vid_pid": vid_pid,
                "hwid": p.hwid or "-",
                "location": p.location or "-",
            }
            known_as = KNOWN_DEVICES.get(vid_pid)
            if known_as:
                info["known_as"] = known_as
            return info
    return None


# USB-to-UART bridge chipsets that need a vendor VCP (Virtual COM Port)
# driver installed on Windows before pyserial/esptool can see them as a COM
# port at all -- distinct from KNOWN_DEVICES above, which is for devices
# Windows already shows fine (debug probes). "auto_downloadable" reflects
# what was actually tested wiring this up: Silicon Labs' and FTDI's driver
# pages return HTTP 403 to a plain (non-browser) request, and WCH's page is
# a JS single-page app whose real download link is fetched from an API at
# render time rather than present in the static HTML -- none of the three
# can currently be fetched headlessly. Kept as a per-chipset flag (rather
# than removing the download/launch code path) since it's a real
# capability, just not one any current entry can use yet.
USB_UART_CHIPSETS = {
    "10C4:EA60": {
        "name": "Silicon Labs CP210x",
        "driver_url": "https://www.silabs.com/developer-tools/usb-to-uart-bridge-vcp-drivers",
        "auto_downloadable": False,
    },
    "1A86:7523": {
        "name": "WCH CH340",
        "driver_url": "https://www.wch.cn/downloads/file/65.html",
        "auto_downloadable": False,
    },
    "1A86:5523": {
        "name": "WCH CH341",
        "driver_url": "https://www.wch.cn/downloads/file/65.html",
        "auto_downloadable": False,
    },
    "0403:6001": {
        "name": "FTDI FT232R",
        "driver_url": "https://ftdichip.com/drivers/vcp-drivers/",
        "auto_downloadable": False,
    },
}


def usb_uart_chipsets():
    """Return {vid_pid: {"name", "driver_url", "auto_downloadable"}, ...}
    for known USB-UART bridge chipsets."""
    return dict(USB_UART_CHIPSETS)


def find_driver(vid_pid):
    """Look up a known USB-UART chipset by VID:PID (case-insensitive)."""
    return USB_UART_CHIPSETS.get(vid_pid.upper())


def windows_problem_devices():
    """Windows-only: devices Device Manager has flagged with a problem
    (e.g. Code 52 "unsigned driver"), via PowerShell's Get-PnpDevice.
    Returns [{"instance_id", "friendly_name", "status", "vid_pid"}, ...],
    or [] on non-Windows or if nothing is flagged."""
    if platform.system() != "Windows":
        return []
    ps_cmd = (
        "Get-PnpDevice -PresentOnly | Where-Object { $_.Status -ne 'OK' "
        "-and $_.InstanceId -match 'VID_' } | Select-Object -Property "
        "Status,FriendlyName,InstanceId | ConvertTo-Json -Compress"
    )
    try:
        result = subprocess.run(
            ["powershell", "-NoProfile", "-NonInteractive", "-Command", ps_cmd],
            capture_output=True, text=True, timeout=15,
        )
    except (OSError, subprocess.TimeoutExpired):
        return []
    if result.returncode != 0 or not result.stdout.strip():
        return []
    try:
        data = json.loads(result.stdout)
    except json.JSONDecodeError:
        return []
    if isinstance(data, dict):  # a single match -- ConvertTo-Json drops the list wrapper
        data = [data]
    devices = []
    for d in data:
        m = re.search(r"VID_([0-9A-Fa-f]{4})&PID_([0-9A-Fa-f]{4})", d.get("InstanceId", ""))
        if not m:
            continue
        devices.append({
            "instance_id": d.get("InstanceId", ""),
            "friendly_name": d.get("FriendlyName", ""),
            "status": d.get("Status", ""),
            "vid_pid": f"{m.group(1).upper()}:{m.group(2).upper()}",
        })
    return devices


def install_driver(vid_pid, log_callback=None):
    """Get the VCP driver installed for a known USB-UART chipset. When the
    vendor's site allows a plain download, fetches the installer and
    launches it (Windows still shows its own UAC/driver-signing prompts --
    this doesn't bypass those, just gets you to them). Otherwise (or on
    non-Windows) opens the vendor's driver page in the default browser
    instead, since a background download can't get past that vendor's
    bot protection. Returns (status, message) where status is one of
    "launched", "opened_browser", "error"."""
    info = find_driver(vid_pid)
    if not info:
        return "error", f"Unknown chipset for {vid_pid} -- not in the known USB-UART bridge table."

    def log(msg):
        if log_callback:
            log_callback(msg + "\n")

    if not info["auto_downloadable"] or platform.system() != "Windows":
        webbrowser.open(info["driver_url"])
        return "opened_browser", (
            f"{info['name']}: opened {info['driver_url']} in your browser -- "
            "download and run the installer from there (this vendor's site "
            "blocks background downloads, or driver install isn't automated "
            "on this OS)."
        )

    log(f"Downloading {info['name']} driver from {info['driver_url']} ...")
    tmp_dir = Path(tempfile.mkdtemp(prefix="board_manager_driver_"))
    archive_path = tmp_dir / "driver.zip"
    try:
        urllib.request.urlretrieve(info["driver_url"], archive_path)
        with zipfile.ZipFile(archive_path) as zf:
            zf.extractall(tmp_dir)
    except (OSError, zipfile.BadZipFile) as e:
        return "error", f"Download/extract failed: {e}"

    setup_exe = next(tmp_dir.rglob("SETUP.EXE"), None) or next(tmp_dir.rglob("*.exe"), None)
    if not setup_exe:
        return "error", f"Downloaded {archive_path}, but found no installer .exe inside it."

    log(f"Launching {setup_exe.name} -- approve the Windows prompt to finish installing.")
    os.startfile(str(setup_exe))
    return "launched", f"Launched {setup_exe} -- finish the install in the window that opened."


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


# ============================================================
# SWD / CMSIS-DAP debug-probe support
# ============================================================
# A deliberately small, explicit table -- not every target OpenOCD ships,
# only the ones this repo has actually worked with. Config filenames are
# OpenOCD's own built-in ones (confirmed installed per the
# hardware-and-tools skill notes), not files this repo provides.
SWD_TARGETS = {
    "msp432": "target/ti_msp432.cfg",
    "tiva-c": "target/stellaris.cfg",
}


def swd_targets():
    """Return {target_name: openocd_config_path, ...} for the targets this
    tool knows about."""
    return dict(SWD_TARGETS)


def _openocd_available():
    return shutil.which("openocd") is not None


def _run_openocd(interface, target_cfg, commands, log_callback=None):
    """Run `openocd -f interface/<interface>.cfg -f <target_cfg> -c
    "<commands>"` as a one-shot subprocess (OpenOCD exits once `commands`
    reaches an `exit`), streaming output the same way _run_esptool() does.
    Returns (returncode, full_output). returncode is 127 with no subprocess
    run at all if openocd isn't on PATH, so callers don't have to special-
    case ImportError/FileNotFoundError themselves."""
    if not _openocd_available():
        msg = ("openocd not found on PATH -- install it before using SWD "
               "commands (see tools/board_manager/README.md / the "
               "hardware-and-tools skill for the confirmed install command).\n")
        if log_callback:
            log_callback(msg)
        return 127, msg
    cmd = ["openocd", "-f", f"interface/{interface}.cfg"]
    if interface == "cmsis-dap":
        # Default backend selection doesn't reliably find a CMSIS-DAPv2
        # (WinUSB/bulk) interface -- confirmed on a Raspberry Pi Debug
        # Probe after a firmware update switched it from v1(HID) to
        # v2(bulk): the plain `interface/cmsis-dap.cfg` alone failed with
        # "unable to find a matching CMSIS-DAP device" until `cmsis-dap
        # backend auto` was set explicitly. `auto` (not a hardcoded
        # `usb_bulk`) so this keeps working for v1/HID-only probes too
        # (e.g. the TI XDS110).
        cmd += ["-c", "cmsis-dap backend auto"]
    cmd += ["-f", target_cfg, "-c", commands]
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


def _unknown_target_error(target):
    return f"unknown target '{target}' -- known targets: {', '.join(sorted(SWD_TARGETS))}"


def swd_connect(target, interface="cmsis-dap", log_callback=None):
    """Read-only connectivity check: connect, let OpenOCD examine the
    target (which happens automatically on `init` for these configs), and
    exit. Safe to run repeatedly while getting physical probe contact
    right -- a real chip ID/examine success in the output means the wiring
    is good; a timeout or junk ID means it isn't yet. This does NOT start
    a live debug session (no GDB server, no breakpoints) -- see this
    project's README for why that's a deliberately different workflow."""
    if target not in SWD_TARGETS:
        msg = _unknown_target_error(target)
        if log_callback:
            log_callback(msg + "\n")
        return {"success": False, "error": msg}
    code, output = _run_openocd(interface, SWD_TARGETS[target], "init; exit", log_callback)
    return {"success": code == 0, "raw": output}


def swd_flash(target, file, interface="cmsis-dap", log_callback=None):
    """Flash+verify+reset a .elf/.bin via OpenOCD's `program` command.
    Destructive — callers must confirm with the user before calling this,
    same as erase_flash()."""
    if target not in SWD_TARGETS:
        return False, _unknown_target_error(target)
    commands = f"program {file} verify reset exit"
    code, output = _run_openocd(interface, SWD_TARGETS[target], commands, log_callback)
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
