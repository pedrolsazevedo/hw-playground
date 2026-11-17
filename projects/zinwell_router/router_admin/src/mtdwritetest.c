/*
 * One-off diagnostic: does a plain write() (no MEMERASE ioctl, which
 * isn't available on this kernel -- see mibtool.c) actually flip bits
 * 0->1 on this NOR flash, or does it silently fail/corrupt?
 *
 * Targets a deep offset within the flash region confirmed completely
 * unused/erased all session (0x240000-0x400000) -- safe regardless of
 * outcome, since nothing on the device reads that region.
 *
 * Usage: mtdwritetest <offset-hex> [device]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <offset-hex> [device]\n", argv[0]);
        return 1;
    }
    unsigned int offset = strtoul(argv[1], NULL, 16);
    const char *dev = (argc > 2) ? argv[2] : "/dev/mtd";

    unsigned char before[16], after_write[16], readback[16];
    /* deliberately the opposite of the first test's pattern where it
     * matters, to force real 0->1 transitions against whatever's
     * currently there (the first run only ever needed 1->0, since it
     * wrote over blank/erased 0xFF flash -- that's not a real test) */
    unsigned char test_pattern[16] = {
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
    };

    int fd = open(dev, O_RDWR);
    if (fd < 0) { perror("open"); return 1; }

    if (lseek(fd, offset, SEEK_SET) != (off_t)offset) { perror("lseek(read)"); return 1; }
    if (read(fd, before, 16) != 16) { perror("read(before)"); return 1; }

    printf("before: ");
    for (int i = 0; i < 16; i++) printf("%02x ", before[i]);
    printf("\n");

    if (lseek(fd, offset, SEEK_SET) != (off_t)offset) { perror("lseek(write)"); return 1; }
    if (write(fd, test_pattern, 16) != 16) { perror("write"); return 1; }

    if (lseek(fd, offset, SEEK_SET) != (off_t)offset) { perror("lseek(readback)"); return 1; }
    if (read(fd, readback, 16) != 16) { perror("read(readback)"); return 1; }
    close(fd);

    printf("wrote:  ");
    for (int i = 0; i < 16; i++) printf("%02x ", test_pattern[i]);
    printf("\n");
    printf("read back: ");
    for (int i = 0; i < 16; i++) printf("%02x ", readback[i]);
    printf("\n");

    int match = (memcmp(test_pattern, readback, 16) == 0);
    printf("result: %s\n", match ? "PLAIN WRITE WORKS CORRECTLY (0->1 transitions succeeded)"
                                  : "MISMATCH -- plain write cannot set bits without erase, as suspected");
    return match ? 0 : 1;
}
