"""
Unpacks a raw 4MB Zinwell ZWA-G120 (RTL8186) flash dump (as pulled via
`cat /dev/mtd` over SSH) into its constituent regions, based on the layout
reverse-engineered by diffing multiple live dumps and cross-referencing
strings pulled from /bin/flash and /bin/webs:

    0x000000-0x005FFF  bootloader (low-entropy, unparsed)
    0x006000-0x007FFF  hsconf  -- hardware config (magic "HS02"): factory
                        MACs, RF calibration tables. 8KB block.
    0x008000-0x00BFFF  dsconf  -- default config (magic "DS03"): factory
                        MIB defaults. 16KB block, 6-byte header
                        (4-byte magic + 2-byte big-endian content length)
                        + content + 1-byte trailing checksum + zero padding.
    0x00C000-0x00FFFF  csconf  -- current config (magic "CS03"): the live
                        MIB table read/written by /bin/flash get/set.
                        Same 16KB block format as dsconf.
    0x010000-0x23FFFF  kernel + ramdisk payload (high-entropy/compressed).
    0x240000-0x3FFFFF  erased/unused (0xFF-filled) on this unit.

Checksum algorithm (confirmed empirically across 4 real snapshots, and
matching the same style used by APLicGen's license checksum): the content
bytes sum to 0 mod 256, i.e. the trailing checksum byte is
`(256 - sum(content[:-1])) & 0xFF`.

This is also the exact format of /web/config.dat, the file served/accepted
by the router's "Salvar/Recuperar Configuracoes" backup-restore page
(goform/formSaveConfig) -- header + content, WITHOUT the zero padding
(so a config.dat is exactly `6 + size_field` bytes).
"""
import argparse
import os
import sys

HSCONF_OFFSET = 0x6000
HSCONF_SIZE = 0x2000
DSCONF_OFFSET = 0x8000
CSCONF_OFFSET = 0xC000
CONF_BLOCK_SIZE = 0x4000
KERNEL_OFFSET = 0x10000


def checksum_ok(content: bytes) -> bool:
    return (sum(content) & 0xFF) == 0


def parse_mib_block(data: bytes, offset: int, block_size: int, expected_magic: bytes):
    blk = data[offset:offset + block_size]
    magic = blk[0:4]
    size_field = int.from_bytes(blk[4:6], "big")
    content_end = 6 + size_field
    content = blk[6:content_end]
    return {
        "offset": offset,
        "magic": magic,
        "magic_ok": magic == expected_magic,
        "size_field": size_field,
        "content_end": content_end,
        "checksum_ok": checksum_ok(content) if content_end <= len(blk) else False,
        "trimmed": blk[:content_end],   # == what /web/config.dat contains
        "full_block": blk,              # includes zero padding to block_size
    }


def find_kernel_end(data: bytes) -> int:
    """First offset (64KB-aligned) from KERNEL_OFFSET onward that's fully erased (0xFF)."""
    block = 0x10000
    off = KERNEL_OFFSET
    while off < len(data):
        chunk = data[off:off + block]
        if chunk.count(0xFF) == len(chunk):
            return off
        off += block
    return len(data)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("flash_dump", help="path to a raw flash dump (e.g. from `cat /dev/mtd`)")
    ap.add_argument("-o", "--outdir", default=None, help="directory to write extracted regions into (default: <dump>.unpacked/)")
    args = ap.parse_args()

    data = open(args.flash_dump, "rb").read()
    print(f"input: {args.flash_dump} ({len(data)} bytes)")
    if len(data) != 4 * 1024 * 1024:
        print(f"WARNING: expected exactly 4194304 bytes (4MB), got {len(data)}", file=sys.stderr)

    outdir = args.outdir or (args.flash_dump + ".unpacked")
    os.makedirs(outdir, exist_ok=True)

    # bootloader
    bootloader = data[0:HSCONF_OFFSET]
    with open(os.path.join(outdir, "bootloader.bin"), "wb") as f:
        f.write(bootloader)
    print(f"\nbootloader: 0x000000-0x{HSCONF_OFFSET:06x} ({len(bootloader)} bytes) -> bootloader.bin")

    # hsconf
    hs = parse_mib_block(data, HSCONF_OFFSET, HSCONF_SIZE, b"HS02")
    with open(os.path.join(outdir, "hsconf.bin"), "wb") as f:
        f.write(hs["full_block"])
    print(f"\nhsconf @0x{HSCONF_OFFSET:06x}: magic={hs['magic']!r} ({'OK' if hs['magic_ok'] else 'MISMATCH'}) "
          f"size_field={hs['size_field']} -> hsconf.bin")

    # dsconf
    ds = parse_mib_block(data, DSCONF_OFFSET, CONF_BLOCK_SIZE, b"DS03")
    with open(os.path.join(outdir, "dsconf.bin"), "wb") as f:
        f.write(ds["full_block"])
    with open(os.path.join(outdir, "dsconf.trimmed.dat"), "wb") as f:
        f.write(ds["trimmed"])
    print(f"\ndsconf @0x{DSCONF_OFFSET:06x}: magic={ds['magic']!r} ({'OK' if ds['magic_ok'] else 'MISMATCH'}) "
          f"size_field={ds['size_field']} checksum={'OK' if ds['checksum_ok'] else 'BAD'} -> dsconf.bin / dsconf.trimmed.dat")

    # csconf
    cs = parse_mib_block(data, CSCONF_OFFSET, CONF_BLOCK_SIZE, b"CS03")
    with open(os.path.join(outdir, "csconf.bin"), "wb") as f:
        f.write(cs["full_block"])
    with open(os.path.join(outdir, "csconf.trimmed.dat"), "wb") as f:
        f.write(cs["trimmed"])
    print(f"\ncsconf @0x{CSCONF_OFFSET:06x}: magic={cs['magic']!r} ({'OK' if cs['magic_ok'] else 'MISMATCH'}) "
          f"size_field={cs['size_field']} checksum={'OK' if cs['checksum_ok'] else 'BAD'} -> csconf.bin / csconf.trimmed.dat")

    # Known-field decode for csconf/dsconf. SSID@0xcb is cross-validated against
    # live `flash get wlan0 SSID` output across many real snapshots and is solid.
    # A byte at 0x4d was *hypothesized* to be LICENCA from a single early diff,
    # but a live `flash get LICENCA` later disagreed with that offset's raw
    # value on a real unit -- treat it as unconfirmed until re-derived properly
    # (e.g. by diffing many more snapshots at known LICENCA values).
    for name, blk in (("dsconf", ds["full_block"]), ("csconf", cs["full_block"])):
        ssid = blk[0xcb:0xdb].split(b"\x00", 1)[0]
        print(f"  {name}: SSID={ssid!r} (LICENCA offset not reliably confirmed -- use `flash get LICENCA` live instead)")

    # kernel + ramdisk payload
    kernel_end = find_kernel_end(data)
    kernel = data[KERNEL_OFFSET:kernel_end]
    with open(os.path.join(outdir, "kernel_ramdisk.bin"), "wb") as f:
        f.write(kernel)
    print(f"\nkernel+ramdisk: 0x{KERNEL_OFFSET:06x}-0x{kernel_end:06x} ({len(kernel)} bytes, high-entropy/compressed) -> kernel_ramdisk.bin")

    # trailing erased region
    trailing = data[kernel_end:]
    erased = trailing.count(0xFF) == len(trailing)
    print(f"\ntrailing region: 0x{kernel_end:06x}-0x{len(data):06x} ({len(trailing)} bytes) "
          f"{'fully erased (0xFF)' if erased else 'NOT fully erased -- inspect manually'}")

    print(f"\nAll regions written to: {outdir}")


if __name__ == "__main__":
    main()
