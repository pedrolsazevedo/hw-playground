#include "setupcode.h"
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

static char g_code[SETUP_CODE_LEN + 1];

void setup_code_init(void) {
    static const char alphabet[] = "23456789ACDEFGHJKLMNPQRSTUVWXYZ"; /* no 0/O/1/I/B, avoids look-alike confusion */
    unsigned char raw[SETUP_CODE_LEN];

    int urandom_fd = open("/dev/urandom", O_RDONLY);
    if (urandom_fd >= 0) {
        if (read(urandom_fd, raw, sizeof(raw)) != (int)sizeof(raw)) {
            /* fall through to time-based fallback below */
            urandom_fd = -1;
        }
        close(urandom_fd);
    }
    if (urandom_fd < 0) {
        unsigned int seed = (unsigned int)getpid();
        for (unsigned int i = 0; i < sizeof(raw); i++) {
            seed = seed * 1103515245u + 12345u;
            raw[i] = (unsigned char)(seed >> 16);
        }
    }

    for (int i = 0; i < SETUP_CODE_LEN; i++) {
        g_code[i] = alphabet[raw[i] % (sizeof(alphabet) - 1)];
    }
    g_code[SETUP_CODE_LEN] = '\0';

    printf("setup code: %s\n", g_code);

    int tty_fd = open("/dev/ttyS0", O_WRONLY | O_NOCTTY);
    if (tty_fd >= 0) {
        char msg[64];
        int n = snprintf(msg, sizeof(msg), "\r\nrouter_admin setup code: %s\r\n", g_code);
        write(tty_fd, msg, n);
        close(tty_fd);
    }
}

const char *setup_code_get(void) {
    return g_code;
}

int setup_code_check(const char *candidate) {
    if (!candidate) return 0;
    return strcmp(candidate, g_code) == 0;
}
