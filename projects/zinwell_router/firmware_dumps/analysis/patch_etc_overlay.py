"""
Unpacks, patches, and repacks the small "/etc config overlay" embedded in
the flash at 0x10000 -- NOT the main root filesystem (that's a separate,
much larger bzip2-compressed blob inside the CSYS-wrapped kernel section
starting at 0x30000, which this script doesn't touch at all).

Layout, reverse-engineered by decompressing the region and finding a
genuine `ustar` tar header inside:
    0x10000: 4-byte big-endian compressed length
    0x10004: gzip stream, decompressing to a plain USTAR tar archive of
             just /etc/* (init.sh, passwd, dropbear host key, etc.)
    ~0x18000 onward: zero padding, until 0x30000 where the CSYS-wrapped
             kernel section begins (see parse_csys_header.py)

This overlay is confirmed to be authoritative for /etc/init.sh -- content
pulled here matches byte-for-byte what `cat /etc/init.sh` returns live
over SSH on the router.

Verified live on real hardware (2026-09-22): a plain lseek+write() to
/dev/mtd correctly performs real 0->1 bit transitions with no MEMERASE
ioctl needed (that ioctl isn't available on this kernel at all -- see
router_admin/src/mibtool.c's top comment). So writing the patched blob
back is just: open /dev/mtd, seek to 0x10000, write the new bytes.

Usage:
    python patch_etc_overlay.py unpack <flash_dump.bin> <out_dir>
    python patch_etc_overlay.py remove-license-gate <out_dir>
    python patch_etc_overlay.py repack <out_dir> <patched_blob.bin>
    python patch_etc_overlay.py splice <flash_dump.bin> <patched_blob.bin> <new_flash_dump.bin>
"""
import gzip
import io
import shutil
import struct
import sys
import tarfile
from pathlib import Path

OVERLAY_OFFSET = 0x10000
MAX_OVERLAY_SPACE = 0x20000  # 0x10000..0x30000, where the CSYS section starts


def unpack(flash_dump_path, out_dir):
    data = Path(flash_dump_path).read_bytes()
    length = struct.unpack(">I", data[OVERLAY_OFFSET:OVERLAY_OFFSET + 4])[0]
    gz_start = OVERLAY_OFFSET + 4
    gz_data = data[gz_start:gz_start + length]
    tar_data = gzip.decompress(gz_data)

    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    with tarfile.open(fileobj=io.BytesIO(tar_data)) as tf:
        tf.extractall(out_dir, filter="tar")
    print(f"unpacked {length} compressed bytes -> {len(tar_data)} byte tar -> {out_dir}")


def remove_license_gate(out_dir):
    init_sh = Path(out_dir) / "etc" / "init.sh"
    text = init_sh.read_text()
    old = '''if [ "$LICENCA" != 0 ] && [ "$HW_NIC0_ADDR" = "$DEF_WLAN0_WLAN_MAC_ADDR" ];then'''
    new = (
        "# Licensing gate removed -- router_admin/src/licensegen.c can still\n"
        "# generate a valid license file if ever needed for compatibility, but\n"
        "# nothing in this firmware should be gated behind LICENCA anymore.\n"
        "if true; then"
    )
    if old not in text:
        raise SystemExit("expected LICENCA gate line not found -- init.sh may have changed, check manually")
    init_sh.write_text(text.replace(old, new))
    print(f"patched {init_sh}")


def repack(out_dir, patched_blob_path):
    out_dir = Path(out_dir)
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w:", format=tarfile.USTAR_FORMAT) as tf:
        for entry in sorted(out_dir.rglob("*")):
            arcname = str(entry.relative_to(out_dir))
            tf.add(entry, arcname=arcname, recursive=False)
    tar_bytes = buf.getvalue()

    gz_buf = io.BytesIO()
    with gzip.GzipFile(fileobj=gz_buf, mode="wb", mtime=0) as gz:
        gz.write(tar_bytes)
    gz_bytes = gz_buf.getvalue()

    blob = struct.pack(">I", len(gz_bytes)) + gz_bytes
    if len(blob) > MAX_OVERLAY_SPACE:
        raise SystemExit(f"repacked blob ({len(blob)} bytes) exceeds available space ({MAX_OVERLAY_SPACE} bytes)")

    Path(patched_blob_path).write_bytes(blob)
    print(f"tar: {len(tar_bytes)} bytes, gzip: {len(gz_bytes)} bytes, "
          f"total blob: {len(blob)} bytes (budget {MAX_OVERLAY_SPACE})")


def splice(flash_dump_path, patched_blob_path, new_flash_dump_path):
    data = bytearray(Path(flash_dump_path).read_bytes())
    blob = Path(patched_blob_path).read_bytes()

    # zero the whole overlay region first (matches the original's zero
    # padding after the compressed data), then write the new blob
    for i in range(OVERLAY_OFFSET, OVERLAY_OFFSET + MAX_OVERLAY_SPACE):
        data[i] = 0
    data[OVERLAY_OFFSET:OVERLAY_OFFSET + len(blob)] = blob

    Path(new_flash_dump_path).write_bytes(data)
    print(f"wrote {new_flash_dump_path} ({len(data)} bytes total)")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    cmd = sys.argv[1]
    if cmd == "unpack":
        unpack(sys.argv[2], sys.argv[3])
    elif cmd == "remove-license-gate":
        remove_license_gate(sys.argv[2])
    elif cmd == "repack":
        repack(sys.argv[2], sys.argv[3])
    elif cmd == "splice":
        splice(sys.argv[2], sys.argv[3], sys.argv[4])
    else:
        print(__doc__)
        sys.exit(1)
