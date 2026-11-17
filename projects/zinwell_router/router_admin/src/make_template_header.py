#!/usr/bin/env python3
"""Regenerates aprouter61_template.h from aprouter61_template.bin.

Usage: python make_template_header.py aprouter61_template.bin aprouter61_template.h
"""
import sys


def main():
    src, dst = sys.argv[1], sys.argv[2]
    data = open(src, "rb").read()
    with open(dst, "w") as f:
        f.write("/* Generated from aprouter61_template.bin -- do not edit by hand.\n")
        f.write(" * The license-file template resource extracted from APLicGen.jar\n")
        f.write(" * (a community-made license generator for this router family,\n")
        f.write(" * decompiled earlier this session -- see firmware_dumps/analysis/\n")
        f.write(" * generate_license.py for the original Python port this C version\n")
        f.write(" * mirrors). Regenerate with:\n")
        f.write(" *   python make_template_header.py aprouter61_template.bin aprouter61_template.h\n")
        f.write(" */\n")
        f.write("#ifndef APROUTER61_TEMPLATE_H\n#define APROUTER61_TEMPLATE_H\n\n")
        f.write(f"#define APROUTER61_TEMPLATE_LEN {len(data)}\n\n")
        f.write("static const unsigned char APROUTER61_TEMPLATE[APROUTER61_TEMPLATE_LEN] = {\n")
        for i in range(0, len(data), 16):
            chunk = data[i:i + 16]
            f.write("    " + ",".join(f"0x{b:02x}" for b in chunk) + ",\n")
        f.write("};\n\n#endif\n")
    print(f"wrote {dst} for {len(data)} bytes")


if __name__ == "__main__":
    main()
