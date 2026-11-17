#include "mib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

static int read_at(int fd, unsigned int offset, unsigned char *buf, unsigned int len) {
    if (lseek(fd, offset, SEEK_SET) != (off_t)offset) return -1;
    unsigned int got = 0;
    while (got < len) {
        int n = read(fd, buf + got, len - got);
        if (n <= 0) return -1;
        got += n;
    }
    return 0;
}

unsigned char mib_checksum(const unsigned char *content, unsigned int len) {
    unsigned int sum = 0;
    for (unsigned int i = 0; i < len; i++) sum += content[i];
    return (unsigned char)((256 - (sum & 0xFF)) & 0xFF);
}

int mib_read_block(const char *dev, unsigned int offset, unsigned int size,
                    const char *expect_magic, mib_block_info_t *out) {
    memset(out, 0, sizeof(*out));

    int fd = open(dev, O_RDONLY);
    if (fd < 0) return -1;

    unsigned char *buf = malloc(size);
    if (!buf) { close(fd); return -1; }

    int rc = read_at(fd, offset, buf, size);
    close(fd);
    if (rc != 0) { free(buf); return -1; }

    memcpy(out->magic, buf, 4);
    out->magic[4] = '\0';
    out->magic_ok = (memcmp(out->magic, expect_magic, 4) == 0);

    out->size_field = (buf[4] << 8) | buf[5];
    out->content_end = 6 + out->size_field;

    if (out->content_end <= size) {
        unsigned int sum = 0;
        for (unsigned int i = 6; i < out->content_end; i++) sum += buf[i];
        out->checksum_ok = ((sum & 0xFF) == 0);
    }

    if (offset == MIB_CSCONF_OFFSET || offset == MIB_DSCONF_OFFSET) {
        if (MIB_SSID_FIELD_OFFSET + MIB_SSID_FIELD_MAXLEN <= size) {
            memcpy(out->ssid, buf + MIB_SSID_FIELD_OFFSET, MIB_SSID_FIELD_MAXLEN);
            out->ssid[MIB_SSID_FIELD_MAXLEN] = '\0';
        }
    }

    free(buf);
    return 0;
}
