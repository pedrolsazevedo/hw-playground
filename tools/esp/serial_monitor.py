import argparse
import time
import sys
import serial

default_log_name = f"{time.strftime('%Y%m%d')}_serial_log.txt"

parser = argparse.ArgumentParser(description="Serial monitor with screen + file logging")
parser.add_argument("port", help="Serial port, e.g. COM3")
parser.add_argument("baud", nargs="?", type=int, default=115200)
parser.add_argument("-o", "--out", default=default_log_name, help=f"Log file path (default: {default_log_name})")
args = parser.parse_args()


def reset_chip(ser):
    # Same DTR/RTS sequence esptool uses to reset into normal run mode
    ser.dtr = False
    ser.rts = True
    time.sleep(0.1)
    ser.rts = False
    time.sleep(0.1)


def timestamp_prefix():
    now = time.time()
    return f"[{time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(now))}.{int(now % 1 * 1000):03d}] ".encode()


def write_line(log_file, data):
    sys.stdout.buffer.write(data)
    sys.stdout.flush()
    log_file.write(data)


def main():
    ser = None
    with open(args.out, "ab", buffering=0) as log_file:
        while True:
            try:
                ser = serial.Serial(args.port, args.baud, timeout=0.2)
                reset_chip(ser)
                while True:
                    line = ser.readline()
                    if line:
                        write_line(log_file, timestamp_prefix() + line)
            except serial.SerialException as e:
                msg = timestamp_prefix() + f"[serial_monitor] port error ({e}), reconnecting...\n".encode()
                write_line(log_file, msg)
                time.sleep(1)
            finally:
                if ser is not None and ser.is_open:
                    ser.close()


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.stdout.write("\n[serial_monitor] stopped (Ctrl+C)\n")
        sys.exit(0)
