#include "licensegen.h"
#include "aprouter61_template.h"
#include <string.h>
#include <stdio.h>
#include <crypt.h>

static int hex_nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

int licensegen_generate(const char *mac_hex, unsigned char *out) {
    if (strlen(mac_hex) != 12) return -1;
    unsigned char mac_bytes[6];
    for (int i = 0; i < 6; i++) {
        int hi = hex_nibble(mac_hex[i * 2]);
        int lo = hex_nibble(mac_hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) return -1;
        mac_bytes[i] = (unsigned char)((hi << 4) | lo);
    }

    unsigned char data[LICENSEGEN_OUTPUT_LEN];
    memcpy(data, APROUTER61_TEMPLATE, LICENSEGEN_OUTPUT_LEN);

    static const int mac_offsets[] = {7, 13, 19, 446};
    for (int i = 0; i < 4; i++) {
        memcpy(data + mac_offsets[i], mac_bytes, 6);
    }

    unsigned int sum = 0;
    for (int i = 6; i < 208; i++) sum += data[i];
    data[208] = (unsigned char)((256 - (sum & 0xFF)) & 0xFF);

    char passwd[32];
    snprintf(passwd, sizeof(passwd), "%slfR3c67H0aq", mac_hex);
    char *crypted = crypt(passwd, "$1$jfm3kaZ2$");
    if (!crypted) return -1;
    char *hash_part = strrchr(crypted, '$');
    if (!hash_part) return -1;
    hash_part++; /* skip the '$' itself */
    size_t hash_len = strlen(hash_part);
    memcpy(data + 5325, hash_part, hash_len);

    sum = 0;
    for (int i = 215; i < 9065; i++) sum += data[i];
    data[9065] = (unsigned char)((256 - (sum & 0xFF)) & 0xFF);

    for (int i = 0; i < LICENSEGEN_OUTPUT_LEN; i++) {
        out[i] = (unsigned char)(~((data[i] + 56) & 0xFF) & 0xFF);
    }

    return 0;
}
