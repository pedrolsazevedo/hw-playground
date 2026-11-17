/*
 * mibtool -- direct reader/writer for the Zinwell ZWA-G120's csconf/dsconf/
 * hsconf MIB blocks, bypassing /bin/flash's CLI (which we found silently
 * no-ops "set" operations once the device's LICENCA flag drops to 0 -- a
 * chicken-and-egg lockout, since that field can't be un-gated through the
 * same gated path).
 *
 * Block format (reverse-engineered by diffing live /dev/mtd dumps and
 * cross-referencing strings pulled from /bin/flash and /bin/webs):
 *   offset 0x000000            bootloader
 *   offset 0x006000, 8KB       hsconf  magic "HS02" (hardware calibration)
 *   offset 0x008000, 16KB      dsconf  magic "DS03" (factory defaults)
 *   offset 0x00C000, 16KB      csconf  magic "CS03" (live config)
 * Each block: 4-byte magic + 2-byte big-endian content length + content +
 * 1-byte trailing checksum, where sum(content bytes) mod 256 == 0.
 *
 * Safety: NOR flash can only clear bits (1->0) with a plain write; setting
 * bits back to 1 requires an erase of the whole containing erase-sector.
 * MEMGETINFO is queried at runtime for the real erase size (don't assume
 * it matches the 16KB block size) and a full read-modify-erase-write cycle
 * is done across sector boundaries so we never touch flash outside the
 * region we intentionally read back in.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/mtd/mtd.h>
#include "mib.h"
#include "licensegen.h"

#define CSCONF_OFFSET MIB_CSCONF_OFFSET
#define DSCONF_OFFSET MIB_DSCONF_OFFSET
#define HSCONF_OFFSET MIB_HSCONF_OFFSET
#define CSCONF_SIZE   MIB_CSCONF_SIZE
#define DSCONF_SIZE   MIB_DSCONF_SIZE
#define HSCONF_SIZE   MIB_HSCONF_SIZE
#define SSID_FIELD_OFFSET MIB_SSID_FIELD_OFFSET
#define SSID_FIELD_MAXLEN MIB_SSID_FIELD_MAXLEN

static int read_at(int fd, unsigned int offset, unsigned char *buf, unsigned int len) {
    if (lseek(fd, offset, SEEK_SET) != (off_t)offset) { perror("lseek"); return -1; }
    unsigned int got = 0;
    while (got < len) {
        int n = read(fd, buf + got, len - got);
        if (n <= 0) { perror("read"); return -1; }
        got += n;
    }
    return 0;
}

static unsigned char checksum_of(const unsigned char *content, unsigned int len) {
    return mib_checksum(content, len);
}

static void dump_block(const char *dev, const char *name, unsigned int offset, unsigned int size, const char *expect_magic) {
    mib_block_info_t info;
    if (mib_read_block(dev, offset, size, expect_magic, &info) != 0) {
        printf("%s @0x%06x: read failed\n", name, offset);
        return;
    }
    printf("%s @0x%06x: magic=\"%s\" (%s) size_field=%u checksum=%s\n",
           name, offset, info.magic,
           info.magic_ok ? "OK" : "MISMATCH",
           info.size_field, info.checksum_ok ? "OK" : "BAD");
    if (offset == CSCONF_OFFSET || offset == DSCONF_OFFSET) {
        printf("  SSID field @0x%02x: \"%s\"\n", SSID_FIELD_OFFSET, info.ssid);
    }
}

static int cmd_dump(const char *dev) {
    dump_block(dev, "hsconf", HSCONF_OFFSET, HSCONF_SIZE, "HS02");
    dump_block(dev, "dsconf", DSCONF_OFFSET, DSCONF_SIZE, "DS03");
    dump_block(dev, "csconf", CSCONF_OFFSET, CSCONF_SIZE, "CS03");
    return 0;
}

/*
 * Safe read-modify-erase-write of a byte range within the flash, respecting
 * the real hardware erase-sector size. `patch_offset`/`patch_len` describe
 * the bytes to change within the device (absolute offsets); `patch_data`
 * is the replacement content for that range.
 */
static int safe_patch(const char *dev, unsigned int patch_offset, const unsigned char *patch_data, unsigned int patch_len) {
    int fd = open(dev, O_RDWR);
    if (fd < 0) { perror("open"); return 1; }

    mtd_info_t info;
    if (ioctl(fd, MEMGETINFO, &info) != 0) { perror("MEMGETINFO"); close(fd); return 1; }
    unsigned int erasesize = info.erasesize;
    printf("device erasesize=%u bytes, total size=%u bytes\n", erasesize, info.size);

    unsigned int sector_start = (patch_offset / erasesize) * erasesize;
    unsigned int sector_end = ((patch_offset + patch_len + erasesize - 1) / erasesize) * erasesize;
    unsigned int sector_len = sector_end - sector_start;
    printf("erasing/rewriting sector-aligned range 0x%06x-0x%06x (%u bytes)\n", sector_start, sector_end, sector_len);

    unsigned char *sector_buf = malloc(sector_len);
    if (read_at(fd, sector_start, sector_buf, sector_len) != 0) { free(sector_buf); close(fd); return 1; }

    /* verify sector_buf currently matches flash before we destroy it with an erase */
    unsigned char *verify_buf = malloc(sector_len);
    if (read_at(fd, sector_start, verify_buf, sector_len) != 0 || memcmp(sector_buf, verify_buf, sector_len) != 0) {
        fprintf(stderr, "pre-erase read verification mismatch, aborting without erasing\n");
        free(sector_buf); free(verify_buf); close(fd); return 1;
    }
    free(verify_buf);

    /* apply the patch into our in-memory copy of the sector */
    memcpy(sector_buf + (patch_offset - sector_start), patch_data, patch_len);

    erase_info_t erase;
    erase.start = sector_start;
    erase.length = sector_len;
    if (ioctl(fd, MEMERASE, &erase) != 0) { perror("MEMERASE"); free(sector_buf); close(fd); return 1; }

    if (lseek(fd, sector_start, SEEK_SET) != (off_t)sector_start) { perror("lseek"); free(sector_buf); close(fd); return 1; }
    unsigned int written = 0;
    while (written < sector_len) {
        int n = write(fd, sector_buf + written, sector_len - written);
        if (n <= 0) { perror("write"); free(sector_buf); close(fd); return 1; }
        written += n;
    }

    /* read back and verify the write actually took */
    unsigned char *readback = malloc(sector_len);
    int ok = (read_at(fd, sector_start, readback, sector_len) == 0) && (memcmp(readback, sector_buf, sector_len) == 0);
    printf("post-write verification: %s\n", ok ? "OK" : "MISMATCH");
    free(readback);
    free(sector_buf);
    close(fd);
    return ok ? 0 : 1;
}

static int cmd_set_ssid(const char *dev, const char *new_ssid) {
    if (strlen(new_ssid) >= SSID_FIELD_MAXLEN) {
        fprintf(stderr, "SSID too long (max %d chars)\n", SSID_FIELD_MAXLEN - 1);
        return 1;
    }

    int fd = open(dev, O_RDONLY);
    if (fd < 0) { perror("open"); return 1; }
    unsigned char block[CSCONF_SIZE];
    if (read_at(fd, CSCONF_OFFSET, block, CSCONF_SIZE) != 0) { close(fd); return 1; }
    close(fd);

    if (memcmp(block, "CS03", 4) != 0) {
        fprintf(stderr, "csconf magic mismatch, refusing to write\n");
        return 1;
    }
    unsigned int size_field = (block[4] << 8) | block[5];
    unsigned int content_end = 6 + size_field;
    if (content_end >= CSCONF_SIZE) {
        fprintf(stderr, "csconf size_field out of range, refusing to write\n");
        return 1;
    }

    char ssid_field[SSID_FIELD_MAXLEN];
    memset(ssid_field, 0, sizeof(ssid_field));
    strcpy(ssid_field, new_ssid);
    memcpy(block + SSID_FIELD_OFFSET, ssid_field, SSID_FIELD_MAXLEN);

    unsigned char new_checksum = checksum_of(block + 6, content_end - 6 - 1);
    block[content_end - 1] = new_checksum;

    unsigned int verify_sum = 0;
    for (unsigned int i = 6; i < content_end; i++) verify_sum += block[i];
    if ((verify_sum & 0xFF) != 0) {
        fprintf(stderr, "internal error: checksum recompute didn't validate, refusing to write\n");
        return 1;
    }

    printf("patching SSID -> \"%s\", new checksum=0x%02x\n", new_ssid, new_checksum);
    return safe_patch(dev, CSCONF_OFFSET, block, CSCONF_SIZE);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr,
            "Usage: %s dump [device]\n"
            "       %s set-ssid <new-ssid> [device]\n"
            "       %s gen-license <mac-hex> <output-file>\n"
            "device defaults to /dev/mtd\n", argv[0], argv[0], argv[0]);
        return 1;
    }
    if (strcmp(argv[1], "dump") == 0) {
        const char *dev = (argc > 2) ? argv[2] : "/dev/mtd";
        return cmd_dump(dev);
    }
    if (strcmp(argv[1], "set-ssid") == 0) {
        if (argc < 3) { fprintf(stderr, "set-ssid needs a value\n"); return 1; }
        const char *dev = (argc > 3) ? argv[3] : "/dev/mtd";
        return cmd_set_ssid(dev, argv[2]);
    }
    if (strcmp(argv[1], "gen-license") == 0) {
        if (argc < 4) { fprintf(stderr, "gen-license needs <mac-hex> <output-file>\n"); return 1; }
        static unsigned char license_buf[LICENSEGEN_OUTPUT_LEN];
        if (licensegen_generate(argv[2], license_buf) != 0) {
            fprintf(stderr, "gen-license failed (bad MAC format? need 12 hex chars)\n");
            return 1;
        }
        FILE *f = fopen(argv[3], "wb");
        if (!f) { perror("fopen"); return 1; }
        fwrite(license_buf, 1, LICENSEGEN_OUTPUT_LEN, f);
        fclose(f);
        printf("wrote %d bytes to %s\n", LICENSEGEN_OUTPUT_LEN, argv[3]);
        return 0;
    }
    fprintf(stderr, "unknown command: %s\n", argv[1]);
    return 1;
}
