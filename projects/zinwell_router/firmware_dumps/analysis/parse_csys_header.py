"""
Parses the "CSYS" firmware update package header format used by these
RTL8186-based AP Router / WAP PRO firmware images, by comparing header
bytes across multiple known files and testing field-meaning hypotheses
(e.g. that some 4-byte field encodes payload size) against each file's
actual size.
"""
import struct
import sys
from pathlib import Path

SAMPLES_DIR = Path(__file__).parent / "samples"

FILES = {
    "APROUTER_1221": SAMPLES_DIR / "APROUTER_1221.bin",
    "aproter6.1": SAMPLES_DIR / "aproter6.1.bin",
    "wappro_mod1": SAMPLES_DIR / "wappro_mod1.bin",
    "wappro_mod3": SAMPLES_DIR / "wappro_mod3.bin",
    "wappro_mod4": SAMPLES_DIR / "wappro_mod4.bin",
}

HEADER_PROBE_LEN = 64


def hexdump(data, offset=0):
    lines = []
    for i in range(0, len(data), 16):
        chunk = data[i:i + 16]
        hex_part = " ".join(f"{b:02x}" for b in chunk)
        ascii_part = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
        lines.append(f"{offset+i:08x}: {hex_part:<47} {ascii_part}")
    return "\n".join(lines)


def main():
    info = {}
    for name, path in FILES.items():
        with open(path, "rb") as f:
            header = f.read(HEADER_PROBE_LEN)
        import os
        size = os.path.getsize(path)
        info[name] = (header, size)
        print(f"=== {name} (size={size}) ===")
        print(hexdump(header))
        print()

    print("=== Field hypothesis testing ===")
    print(f"{'name':<15} {'magic':<6} {'f8_9':<6} {'f12_15(BE)':<12} {'file_size':<10} {'size-f12_15(BE)':<16}")
    for name, (header, size) in info.items():
        magic = header[0:4].decode(errors="replace")
        f8_9 = header[8:10].hex()
        f12_15_be = struct.unpack(">I", header[12:16])[0]
        print(f"{name:<15} {magic:<6} {f8_9:<6} {f12_15_be:<12} {size:<10} {size - f12_15_be:<16}")


if __name__ == "__main__":
    main()
