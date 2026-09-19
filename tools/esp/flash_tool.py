import argparse
import datetime
import subprocess
import sys
from pathlib import Path

DEFAULT_FLASH_SIZE = 0x400000  # 4MB

parser = argparse.ArgumentParser(description="Download (dump) or upload (flash) an ESP32 .bin over esptool")
sub = parser.add_subparsers(dest="action", required=True)

dl = sub.add_parser("download", help="Read flash contents into a .bin file")
dl.add_argument("file", help="Output .bin path, e.g. dumps/flash_backup.bin")
dl.add_argument("--port", default="COM3")
dl.add_argument("--baud", type=int, default=460800)
dl.add_argument("--offset", default="0x0")
dl.add_argument("--size", default=hex(DEFAULT_FLASH_SIZE))

up = sub.add_parser("upload", help="Write a .bin file to flash")
up.add_argument("file", help="Input .bin path to flash")
up.add_argument("--port", default="COM3")
up.add_argument("--baud", type=int, default=460800)
up.add_argument("--offset", default="0x0")

parser.add_argument("-o", "--log", help="Log file path (default: logs/flash_tool_<action>_<timestamp>.log)")

args = parser.parse_args()

log_path = args.log
if not log_path:
    timestamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    log_path = Path(__file__).parent / "logs" / f"flash_tool_{args.action}_{timestamp}.log"
log_path = Path(log_path)
log_path.parent.mkdir(parents=True, exist_ok=True)

if args.action == "download":
    cmd = ["python", "-m", "esptool", "--port", args.port, "--baud", str(args.baud),
           "read-flash", args.offset, args.size, args.file]
else:
    cmd = ["python", "-m", "esptool", "--port", args.port, "--baud", str(args.baud),
           "write-flash", args.offset, args.file]

with open(log_path, "ab", buffering=0) as log_file:
    header = f"$ {' '.join(cmd)}\n".encode()
    sys.stdout.buffer.write(header)
    log_file.write(header)

    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    for line in proc.stdout:
        sys.stdout.buffer.write(line)
        sys.stdout.flush()
        log_file.write(line)
    proc.wait()

sys.exit(proc.returncode)
