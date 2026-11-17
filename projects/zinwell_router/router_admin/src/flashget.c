#include "flashget.h"
#include <stdio.h>
#include <string.h>

int flash_get(const char *wlan_iface, const char *mib_name, char *out, unsigned int out_size) {
    char cmd[128];
    if (wlan_iface) {
        snprintf(cmd, sizeof(cmd), "/bin/flash get %s %s 2>/dev/null", wlan_iface, mib_name);
    } else {
        snprintf(cmd, sizeof(cmd), "/bin/flash get %s 2>/dev/null", mib_name);
    }

    FILE *fp = popen(cmd, "r");
    if (!fp) { out[0] = '\0'; return -1; }

    char line[512];
    int found = -1;
    if (fgets(line, sizeof(line), fp) != NULL) {
        /* expected form: MIB_NAME=value  or  MIB_NAME="value" */
        char *eq = strchr(line, '=');
        if (eq) {
            char *val = eq + 1;
            size_t len = strlen(val);
            while (len > 0 && (val[len-1] == '\n' || val[len-1] == '\r')) val[--len] = '\0';
            if (len >= 2 && val[0] == '"' && val[len-1] == '"') {
                val[len-1] = '\0';
                val++;
            }
            snprintf(out, out_size, "%s", val);
            found = 0;
        }
    }
    pclose(fp);
    if (found != 0) out[0] = '\0';
    return found;
}
