/*
 * Shared reader for the Zinwell ZWA-G120's csconf/dsconf/hsconf MIB blocks.
 * See mibtool.c's top comment for the reverse-engineered block format.
 */
#ifndef MIB_H
#define MIB_H

#define MIB_HSCONF_OFFSET 0x6000
#define MIB_DSCONF_OFFSET 0x8000
#define MIB_CSCONF_OFFSET 0xC000
#define MIB_HSCONF_SIZE   0x2000
#define MIB_DSCONF_SIZE   0x4000
#define MIB_CSCONF_SIZE   0x4000
#define MIB_SSID_FIELD_OFFSET 0xcb
#define MIB_SSID_FIELD_MAXLEN 16

typedef struct {
    char magic[5];       /* 4 bytes + NUL */
    unsigned int size_field;
    unsigned int content_end;
    int magic_ok;
    int checksum_ok;
    char ssid[MIB_SSID_FIELD_MAXLEN + 1];
} mib_block_info_t;

/* Reads `size` bytes at `offset` from `dev` and parses the MIB header.
 * `expect_magic` (4 chars, no NUL needed) is compared against what's read.
 * Returns 0 on success (I/O succeeded; check magic_ok/checksum_ok
 * separately), -1 on I/O failure. */
int mib_read_block(const char *dev, unsigned int offset, unsigned int size,
                    const char *expect_magic, mib_block_info_t *out);

/* Additive checksum used throughout this firmware's MIB storage and the
 * license generator: chosen so sum(content bytes) mod 256 == 0. Returns
 * the checksum byte for `content[0..len)` (i.e. NOT including a trailing
 * checksum byte already in the buffer). */
unsigned char mib_checksum(const unsigned char *content, unsigned int len);

#endif
