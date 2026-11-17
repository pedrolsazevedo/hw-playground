/*
 * Writes a patched /etc-overlay blob (see firmware_dumps/analysis/
 * patch_etc_overlay.py) to /dev/mtd at the confirmed overlay offset
 * (0x10000), then reads it back and verifies byte-for-byte before
 * reporting success -- this only ever touches the small config overlay,
 * never the kernel/ramdisk section starting at 0x30000.
 *
 * Relies on the plain-write() 0->1 bit-transition behavior verified live
 * on this exact hardware via mtdwritetest.c before this tool was written
 * -- see router_admin/CHANGELOG.md.
 *
 * Usage: overlaywrite <blob-file> [device]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define OVERLAY_OFFSET 0x10000
#define OVERLAY_SPACE  0x20000  /* 0x10000..0x30000 */

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <blob-file> [device]\n", argv[0]);
        return 1;
    }
    const char *blob_path = argv[1];
    const char *dev = (argc > 2) ? argv[2] : "/dev/mtd";

    FILE *bf = fopen(blob_path, "rb");
    if (!bf) { perror("fopen(blob)"); return 1; }
    unsigned char blob[OVERLAY_SPACE];
    size_t blob_len = fread(blob, 1, sizeof(blob), bf);
    fclose(bf);
    if (blob_len == 0 || blob_len >= OVERLAY_SPACE) {
        fprintf(stderr, "blob size %zu out of expected range\n", blob_len);
        return 1;
    }
    printf("blob is %zu bytes (budget %d)\n", blob_len, OVERLAY_SPACE);

    /* zero-pad to the full overlay space so we fully overwrite any
     * leftover tail from the previous (larger or smaller) blob */
    unsigned char padded[OVERLAY_SPACE];
    memset(padded, 0, sizeof(padded));
    memcpy(padded, blob, blob_len);

    int fd = open(dev, O_RDWR);
    if (fd < 0) { perror("open"); return 1; }

    if (lseek(fd, OVERLAY_OFFSET, SEEK_SET) != OVERLAY_OFFSET) { perror("lseek(write)"); close(fd); return 1; }
    ssize_t written = write(fd, padded, sizeof(padded));
    if (written != (ssize_t)sizeof(padded)) {
        fprintf(stderr, "short write: %zd of %zu\n", written, sizeof(padded));
        close(fd);
        return 1;
    }
    printf("wrote %zu bytes at 0x%x\n", sizeof(padded), OVERLAY_OFFSET);

    unsigned char readback[OVERLAY_SPACE];
    if (lseek(fd, OVERLAY_OFFSET, SEEK_SET) != OVERLAY_OFFSET) { perror("lseek(readback)"); close(fd); return 1; }
    ssize_t got = read(fd, readback, sizeof(readback));
    close(fd);
    if (got != (ssize_t)sizeof(readback)) {
        fprintf(stderr, "short read: %zd of %zu\n", got, sizeof(readback));
        return 1;
    }

    int match = (memcmp(padded, readback, sizeof(padded)) == 0);
    printf("verification: %s\n", match ? "OK -- readback matches exactly" : "MISMATCH");
    return match ? 0 : 1;
}
