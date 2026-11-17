"""
Reimplementation of APLicGen's APRouter61.generateLicense()/encodeLicense(),
decompiled from APLicGen.jar (CFR). Produces the same license .dat file the
original Java GUI tool would, for a given MAC address, without needing to
drive the Swing GUI headlessly.

The MD5-crypt step shells out to `openssl passwd -1`, which implements the
exact same standard $1$ algorithm as the decompiled MD5Crypt.java.
"""
import subprocess
import sys
from pathlib import Path

# Same template embedded in router_admin/src/aprouter61_template.h (see
# make_template_header.py there) -- this is the original .bin form,
# extracted from APLicGen.jar's resources.
TEMPLATE_PATH = Path(__file__).parent.parent.parent / "router_admin" / "src" / "aprouter61_template.bin"


def md5_crypt(password, salt):
    out = subprocess.run(
        ["openssl", "passwd", "-1", "-salt", salt, password],
        capture_output=True, text=True, check=True,
    ).stdout.strip()
    # out looks like "$1$<salt>$<hash>" -- strip the "$1$<salt>$" prefix (12 chars for an 8-char salt).
    prefix = f"$1${salt}$"
    assert out.startswith(prefix), f"unexpected openssl output: {out!r}"
    return out[len(prefix):]


def generate_license(mac_hex, out_path):
    with open(TEMPLATE_PATH, "rb") as f:
        data = bytearray(f.read())

    mac_bytes = bytes.fromhex(mac_hex)

    for offset in (7, 13, 19, 446):
        data[offset:offset + len(mac_bytes)] = mac_bytes

    checksum1 = (256 - (sum(data[6:208]) & 0xFF)) & 0xFF
    data[208] = checksum1

    hash_part = md5_crypt(mac_hex + "lfR3c67H0aq", "jfm3kaZ2")
    hash_bytes = hash_part.encode("ascii")
    data[5325:5325 + len(hash_bytes)] = hash_bytes

    checksum2 = (256 - (sum(data[215:9065]) & 0xFF)) & 0xFF
    data[9065] = checksum2

    obfuscated = bytearray(len(data))
    for i, b in enumerate(data):
        obfuscated[i] = (~((b + 56) & 0xFF)) & 0xFF

    with open(out_path, "wb") as f:
        f.write(obfuscated)

    print(f"checksum1 (offset 208): 0x{checksum1:02x}")
    print(f"md5crypt hash (offset 5325): {hash_part}")
    print(f"checksum2 (offset 9065): 0x{checksum2:02x}")
    print(f"wrote {len(obfuscated)} bytes to {out_path}")


if __name__ == "__main__":
    mac = sys.argv[1] if len(sys.argv) > 1 else "00059E80BEF7"
    out = sys.argv[2] if len(sys.argv) > 2 else f"{mac}.dat"
    generate_license(mac, out)
