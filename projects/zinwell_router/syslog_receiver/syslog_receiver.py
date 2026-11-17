"""
Minimal UDP syslog receiver for capturing the router's remote log output
(if its web UI has a "Remote Log Server" setting under System Log). Logs
to both stdout and a date-prefixed file under /logs, same screen+file
convention used by the other scripts in this repo.
"""
import socket
import time
from pathlib import Path

LISTEN_PORT = 514
LOG_DIR = Path("/logs")


def timestamp():
    return time.strftime("%Y-%m-%d %H:%M:%S")


def main():
    LOG_DIR.mkdir(parents=True, exist_ok=True)
    log_path = LOG_DIR / f"{time.strftime('%Y%m%d')}_router_syslog.log"
    log_file = open(log_path, "a", buffering=1, encoding="utf-8", errors="replace")

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("0.0.0.0", LISTEN_PORT))

    print(f"Listening for syslog UDP messages on 0.0.0.0:{LISTEN_PORT}")
    print(f"Logging to {log_path}")

    while True:
        data, addr = sock.recvfrom(65536)
        line = f"[{timestamp()}] {addr[0]}: {data.decode(errors='replace')}"
        print(line, flush=True)
        log_file.write(line + "\n")


if __name__ == "__main__":
    main()
