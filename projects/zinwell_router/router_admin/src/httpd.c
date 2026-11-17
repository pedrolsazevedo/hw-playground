/*
 * router_admin's HTTP server -- a redesigned, simplified replacement for
 * the vendor's ~40-page webs/.asp UI, not a 1:1 clone. Groups everything
 * into four sections instead: Dashboard, Network, Wireless, System.
 *
 * Still :8080, not :80, so it runs side-by-side with the existing webs
 * during development. Single-threaded blocking accept loop -- fine for an
 * embedded admin UI, matches this system's constraints (uClibc, 4MB
 * RAM/flash, no threading library assumed available).
 *
 * Reads are live: block-level integrity (magic/checksum) comes straight
 * from /dev/mtd via mib.c; individual field values come from `flash get`
 * via flashget.c, which gives us complete, correctly-formatted values
 * (IPs, per-wlan fields) without hand-mapping every byte offset ourselves.
 *
 * Writes are NOT implemented yet -- /bin/flash's `set` path is what we
 * found gets silently gated once LICENCA drops to 0 (see mibtool.c and
 * the project README), so this UI is read-only for now. Settings pages
 * show current values with a note explaining why there's no save button
 * yet, rather than pretending to support edits that wouldn't persist.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/utsname.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "mib.h"
#include "flashget.h"
#include "page.h"
#include "wizard.h"
#include "setupcode.h"

#define PORT 8080
#define BACKLOG 8
#define MTD_DEVICE "/dev/mtd"

static void send_response(int client_fd, const char *status, const char *content_type, const char *body) {
    char header[256];
    int body_len = strlen(body);
    int header_len = snprintf(header, sizeof(header),
        "HTTP/1.0 %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n", status, content_type, body_len);
    write(client_fd, header, header_len);
    write(client_fd, body, body_len);
}

static void render_dashboard(char *out, size_t out_size) {
    char nav[1600];
    page_write_header(nav, sizeof(nav), "/");

    mib_block_info_t cs, ds, hs;
    int cs_ok = (mib_read_block(MTD_DEVICE, MIB_CSCONF_OFFSET, MIB_CSCONF_SIZE, "CS03", &cs) == 0);
    int ds_ok = (mib_read_block(MTD_DEVICE, MIB_DSCONF_OFFSET, MIB_DSCONF_SIZE, "DS03", &ds) == 0);
    int hs_ok = (mib_read_block(MTD_DEVICE, MIB_HSCONF_OFFSET, MIB_HSCONF_SIZE, "HS02", &hs) == 0);

    char licenca[32] = "?";
    flash_get(NULL, "LICENCA", licenca, sizeof(licenca));

    char uptime_str[64] = "?";
    FILE *up = fopen("/proc/uptime", "r");
    if (up) {
        double secs = 0;
        if (fscanf(up, "%lf", &secs) == 1) {
            int h = (int)secs / 3600, m = ((int)secs % 3600) / 60;
            snprintf(uptime_str, sizeof(uptime_str), "%dh %dm", h, m);
        }
        fclose(up);
    }

    snprintf(out, out_size,
        "%s"
        "<h1>Dashboard</h1>"
        "<p>Live status, read directly from flash and the running system --"
        " not going through the ASP UI's rendering at all.</p>"
        "<table>"
        "<tr><th colspan=\"2\">Config blocks (/dev/mtd)</th></tr>"
        "<tr><td>hsconf (hardware calib.)</td><td class=\"%s\">%s</td></tr>"
        "<tr><td>dsconf (factory defaults)</td><td class=\"%s\">%s</td></tr>"
        "<tr><td>csconf (live config)</td><td class=\"%s\">%s</td></tr>"
        "<tr><th colspan=\"2\">System</th></tr>"
        "<tr><td>Uptime</td><td>%s</td></tr>"
        "<tr><td>License flag</td><td>%s</td></tr>"
        "</table>"
        "<p><a href=\"/api/status\">/api/status</a> (JSON)</p>"
        "%s",
        nav,
        (hs_ok && hs.checksum_ok) ? "ok" : "bad", (hs_ok && hs.checksum_ok) ? "OK" : "BAD",
        (ds_ok && ds.checksum_ok) ? "ok" : "bad", (ds_ok && ds.checksum_ok) ? "OK" : "BAD",
        (cs_ok && cs.checksum_ok) ? "ok" : "bad", (cs_ok && cs.checksum_ok) ? "OK" : "BAD",
        uptime_str, licenca,
        PAGE_FOOT);
}

static void render_network(char *out, size_t out_size) {
    char nav[1600];
    page_write_header(nav, sizeof(nav), "/network");

    char ip[32]="?", mask[32]="?", gw[32]="?", dhcp_mode[8]="?";
    char wan_dhcp[8]="?", wan_ip[32]="?", wan_mask[32]="?", wan_gw[32]="?";
    char op_mode[8]="?";
    flash_get(NULL, "IP_ADDR", ip, sizeof(ip));
    flash_get(NULL, "SUBNET_MASK", mask, sizeof(mask));
    flash_get(NULL, "DEFAULT_GATEWAY", gw, sizeof(gw));
    flash_get(NULL, "DHCP", dhcp_mode, sizeof(dhcp_mode));
    flash_get(NULL, "WAN_DHCP", wan_dhcp, sizeof(wan_dhcp));
    flash_get(NULL, "WAN_IP_ADDR", wan_ip, sizeof(wan_ip));
    flash_get(NULL, "WAN_SUBNET_MASK", wan_mask, sizeof(wan_mask));
    flash_get(NULL, "WAN_DEFAULT_GATEWAY", wan_gw, sizeof(wan_gw));
    flash_get(NULL, "OP_MODE", op_mode, sizeof(op_mode));

    snprintf(out, out_size,
        "%s"
        "<h1>Network</h1>"
        "<div class=\"note\">Read-only for now -- settings writes aren't wired up yet "
        "(see the project README for why). Showing live values from <code>flash get</code>.</div>"
        "<table>"
        "<tr><th colspan=\"2\">LAN</th></tr>"
        "<tr><td>Operation mode</td><td>%s (0=static,1=dhcp-client,2=dhcp-server; DHCP field has a known firmware bug, see README)</td></tr>"
        "<tr><td>IP address</td><td>%s</td></tr>"
        "<tr><td>Subnet mask</td><td>%s</td></tr>"
        "<tr><td>Gateway</td><td>%s</td></tr>"
        "<tr><th colspan=\"2\">WAN</th></tr>"
        "<tr><td>Mode</td><td>%s (0=static,1=dhcp,3=pppoe,4=pptp)</td></tr>"
        "<tr><td>IP address</td><td>%s</td></tr>"
        "<tr><td>Subnet mask</td><td>%s</td></tr>"
        "<tr><td>Gateway</td><td>%s</td></tr>"
        "</table>"
        "<h2>Reconnect LAN (br0)</h2>"
        "<p>Runs <code>/bin/dhcpc.sh br0 no</code> -- a one-shot DHCP request "
        "that automatically falls back to the static IP/mask/gateway above if "
        "no DHCP server responds. This is a live network action, not a MIB "
        "write, so it isn't affected by the write-path issues noted above -- "
        "but like the static-config DHCP field itself, it doesn't persist "
        "across a reboot yet.</p>"
        "<form method=\"POST\" action=\"/network/reconnect\">"
        "<button class=\"btn\" type=\"submit\">Reconnect (DHCP, falls back to static)</button>"
        "</form>"
        "%s",
        nav, dhcp_mode, ip, mask, gw, wan_dhcp, wan_ip, wan_mask, wan_gw, PAGE_FOOT);
    (void)op_mode;
}

static void render_reconnect_result(char *out, size_t out_size) {
    char nav[1600];
    page_write_header(nav, sizeof(nav), "/network");

    int rc = system("/bin/dhcpc.sh br0 no > /tmp/dhcpc_reconnect.log 2>&1");

    char br0_addr[64] = "(couldn't read)";
    FILE *fp = popen("ifconfig br0 2>/dev/null | grep 'inet addr'", "r");
    if (fp) {
        char line[256];
        if (fgets(line, sizeof(line), fp)) {
            char *p = strstr(line, "inet addr:");
            if (p) {
                p += strlen("inet addr:");
                char *end = strchr(p, ' ');
                if (end) *end = '\0';
                snprintf(br0_addr, sizeof(br0_addr), "%s", p);
            }
        }
        pclose(fp);
    }

    snprintf(out, out_size,
        "%s<h1>Reconnect Result</h1>"
        "<table>"
        "<tr><td>dhcpc.sh exit status</td><td>%d</td></tr>"
        "<tr><td>br0 address now</td><td>%s</td></tr>"
        "</table>"
        "<a class=\"btn\" href=\"/network\">Back to Network</a>"
        "%s",
        nav, rc, br0_addr, PAGE_FOOT);
}

static void render_wireless(char *out, size_t out_size) {
    char nav[1600];
    page_write_header(nav, sizeof(nav), "/wireless");

    char ssid[64]="?", channel[8]="?", encrypt[8]="?", hidden[8]="?", disabled[8]="?";
    flash_get("wlan0", "SSID", ssid, sizeof(ssid));
    flash_get("wlan0", "CHANNEL", channel, sizeof(channel));
    flash_get("wlan0", "ENCRYPT", encrypt, sizeof(encrypt));
    flash_get("wlan0", "HIDDEN_SSID", hidden, sizeof(hidden));
    flash_get("wlan0", "WLAN_DISABLED", disabled, sizeof(disabled));

    snprintf(out, out_size,
        "%s"
        "<h1>Wireless</h1>"
        "<div class=\"note\">Read-only for now -- see Network page's note.</div>"
        "<table>"
        "<tr><td>SSID</td><td>%s</td></tr>"
        "<tr><td>Channel</td><td>%s</td></tr>"
        "<tr><td>Encryption</td><td>%s (0=open, see webs' encrypt enum for others)</td></tr>"
        "<tr><td>Hidden SSID</td><td>%s</td></tr>"
        "<tr><td>Radio disabled</td><td>%s</td></tr>"
        "</table>"
        "%s",
        nav, ssid, channel, encrypt, hidden, disabled, PAGE_FOOT);
}

static void render_system(char *out, size_t out_size) {
    char nav[1600];
    page_write_header(nav, sizeof(nav), "/system");

    struct utsname uts;
    char kernel[128] = "?";
    if (uname(&uts) == 0) {
        snprintf(kernel, sizeof(kernel), "%s %s (%s)", uts.sysname, uts.release, uts.machine);
    }

    char admin_user[32]="?", licenca[32]="?";
    flash_get(NULL, "SUPER_NAME", admin_user, sizeof(admin_user));
    flash_get(NULL, "LICENCA", licenca, sizeof(licenca));

    snprintf(out, out_size,
        "%s"
        "<h1>System</h1>"
        "<table>"
        "<tr><td>Kernel</td><td>%s</td></tr>"
        "<tr><td>Admin username (SUPER_NAME)</td><td>%s</td></tr>"
        "<tr><td>License flag</td><td>%s</td></tr>"
        "</table>"
        "<p>Reboot works for real -- it's a plain <code>system(\"reboot\")</code> "
        "call, no MIB writes involved, so it isn't blocked by the licensing-gate "
        "issue affecting settings changes. Password change and firmware/config "
        "upload still aren't wired up (those need real write support).</p>"
        "<form method=\"POST\" action=\"/system/reboot\" "
        "onsubmit=\"return confirm('Reboot the router now?')\">"
        "<button class=\"btn\" type=\"submit\">Reboot</button>"
        "</form>"
        "%s",
        nav, kernel, admin_user, licenca, PAGE_FOOT);
}

static void render_firewall(char *out, size_t out_size) {
    char nav[1600];
    page_write_header(nav, sizeof(nav), "/firewall");

    char dmz_enabled[8]="?", dmz_host[32]="?", portfw_enabled[8]="?", portfw_num[8]="?", portfw_tbl[512]="";
    flash_get(NULL, "DMZ_ENABLED", dmz_enabled, sizeof(dmz_enabled));
    flash_get(NULL, "DMZ_HOST", dmz_host, sizeof(dmz_host));
    flash_get(NULL, "PORTFW_ENABLED", portfw_enabled, sizeof(portfw_enabled));
    flash_get(NULL, "PORTFW_TBL_NUM", portfw_num, sizeof(portfw_num));
    flash_get(NULL, "PORTFW_TBL", portfw_tbl, sizeof(portfw_tbl));

    snprintf(out, out_size,
        "%s"
        "<h1>Firewall</h1>"
        "<div class=\"note\">Read-only for now -- see Network page's note.</div>"
        "<table>"
        "<tr><th colspan=\"2\">DMZ</th></tr>"
        "<tr><td>Enabled</td><td>%s</td></tr>"
        "<tr><td>Host</td><td>%s</td></tr>"
        "<tr><th colspan=\"2\">Port Forwarding</th></tr>"
        "<tr><td>Enabled</td><td>%s</td></tr>"
        "<tr><td>Rule count</td><td>%s</td></tr>"
        "<tr><td>Raw table</td><td><code>%s</code></td></tr>"
        "</table>"
        "<p>IP/MAC/port filtering rules aren't shown here yet -- only DMZ and "
        "port forwarding so far.</p>"
        "%s",
        nav, dmz_enabled, dmz_host, portfw_enabled, portfw_num,
        portfw_tbl[0] ? portfw_tbl : "(empty)", PAGE_FOOT);
}

static void render_advanced(char *out, size_t out_size) {
    char nav[1600];
    page_write_header(nav, sizeof(nav), "/advanced");

    char ntp_enabled[8]="?", ntp_tz[8]="?", ntp_ip1[32]="?";
    char ddns_enabled[8]="?", ddns_type[8]="?", ddns_domain[64]="?";
    char watchdog_ip[32]="?", watchdog_tempo[8]="?";
    flash_get(NULL, "NTP_ENABLED", ntp_enabled, sizeof(ntp_enabled));
    flash_get(NULL, "NTP_TIMEZONE", ntp_tz, sizeof(ntp_tz));
    flash_get(NULL, "NTP_SERVER_IP1", ntp_ip1, sizeof(ntp_ip1));
    flash_get(NULL, "DDNS_ENABLED", ddns_enabled, sizeof(ddns_enabled));
    flash_get(NULL, "DDNS_TYPE", ddns_type, sizeof(ddns_type));
    flash_get(NULL, "DDNS_DOMAIN_NAME", ddns_domain, sizeof(ddns_domain));
    flash_get(NULL, "WATCHDOG_IP", watchdog_ip, sizeof(watchdog_ip));
    flash_get(NULL, "WATCH_TEMPO", watchdog_tempo, sizeof(watchdog_tempo));

    snprintf(out, out_size,
        "%s"
        "<h1>Advanced</h1>"
        "<div class=\"note\">Read-only for now -- see Network page's note.</div>"
        "<table>"
        "<tr><th colspan=\"2\">NTP</th></tr>"
        "<tr><td>Enabled</td><td>%s</td></tr>"
        "<tr><td>Timezone</td><td>%s</td></tr>"
        "<tr><td>Server</td><td>%s</td></tr>"
        "<tr><th colspan=\"2\">Dynamic DNS</th></tr>"
        "<tr><td>Enabled</td><td>%s</td></tr>"
        "<tr><td>Type</td><td>%s</td></tr>"
        "<tr><td>Domain</td><td>%s</td></tr>"
        "<tr><th colspan=\"2\">Connectivity Watchdog</th></tr>"
        "<tr><td>Ping target</td><td>%s</td></tr>"
        "<tr><td>Interval (s)</td><td>%s</td></tr>"
        "</table>"
        "%s",
        nav, ntp_enabled, ntp_tz, ntp_ip1, ddns_enabled, ddns_type, ddns_domain,
        watchdog_ip, watchdog_tempo, PAGE_FOOT);
}

static void render_status_json(char *out, size_t out_size) {
    mib_block_info_t cs, ds;
    int cs_ok = (mib_read_block(MTD_DEVICE, MIB_CSCONF_OFFSET, MIB_CSCONF_SIZE, "CS03", &cs) == 0);
    int ds_ok = (mib_read_block(MTD_DEVICE, MIB_DSCONF_OFFSET, MIB_DSCONF_SIZE, "DS03", &ds) == 0);

    snprintf(out, out_size,
        "{\"csconf\":{\"read_ok\":%s,\"checksum_ok\":%s,\"ssid\":\"%s\"},"
        "\"dsconf\":{\"read_ok\":%s,\"checksum_ok\":%s,\"ssid\":\"%s\"}}",
        cs_ok ? "true" : "false", (cs_ok && cs.checksum_ok) ? "true" : "false", cs_ok ? cs.ssid : "",
        ds_ok ? "true" : "false", (ds_ok && ds.checksum_ok) ? "true" : "false", ds_ok ? ds.ssid : ""
    );
}

static void handle_client(int client_fd) {
    char req[2048];
    int n = read(client_fd, req, sizeof(req) - 1);
    if (n <= 0) { close(client_fd); return; }
    req[n] = '\0';

    char method[8] = {0}, path[256] = {0};
    sscanf(req, "%7s %255s", method, path);
    printf("%s %s\n", method, path);

    /* split off a "?code=XXXXXX" query string, if present -- the only
     * query param this server understands */
    char code[64] = "";
    char *qmark = strchr(path, '?');
    if (qmark) {
        *qmark = '\0';
        char *q = qmark + 1;
        char *code_param = strstr(q, "code=");
        if (code_param) {
            code_param += 5;
            int i = 0;
            while (code_param[i] && code_param[i] != '&' && i < (int)sizeof(code) - 1) {
                code[i] = code_param[i];
                i++;
            }
            code[i] = '\0';
        }
    }

    static char body[6144];
    if (strcmp(path, "/api/status") == 0) {
        render_status_json(body, sizeof(body));
        send_response(client_fd, "200 OK", "application/json", body);
    } else if (strcmp(path, "/") == 0) {
        render_dashboard(body, sizeof(body));
        send_response(client_fd, "200 OK", "text/html", body);
    } else if (strcmp(path, "/network") == 0) {
        render_network(body, sizeof(body));
        send_response(client_fd, "200 OK", "text/html", body);
    } else if (strcmp(path, "/network/reconnect") == 0 && strcmp(method, "POST") == 0) {
        render_reconnect_result(body, sizeof(body));
        send_response(client_fd, "200 OK", "text/html", body);
    } else if (strcmp(path, "/wireless") == 0) {
        render_wireless(body, sizeof(body));
        send_response(client_fd, "200 OK", "text/html", body);
    } else if (strcmp(path, "/system") == 0) {
        render_system(body, sizeof(body));
        send_response(client_fd, "200 OK", "text/html", body);
    } else if (strcmp(path, "/firewall") == 0) {
        render_firewall(body, sizeof(body));
        send_response(client_fd, "200 OK", "text/html", body);
    } else if (strcmp(path, "/advanced") == 0) {
        render_advanced(body, sizeof(body));
        send_response(client_fd, "200 OK", "text/html", body);
    } else if (strncmp(path, "/wizard", 7) == 0 && (path[7] == '\0' || path[7] == '/')) {
        const char *step = (path[7] == '/') ? path + 8 : "";
        render_wizard_step(step, code, body, sizeof(body));
        send_response(client_fd, "200 OK", "text/html", body);
    } else if (strcmp(path, "/system/reboot") == 0 && strcmp(method, "POST") == 0) {
        send_response(client_fd, "200 OK", "text/html",
            "<html><body>Rebooting... this page won't load again until it's "
            "back up. <a href=\"/\">Dashboard</a></body></html>");
        fflush(stdout);
        system("reboot");
    } else {
        send_response(client_fd, "404 Not Found", "text/plain", "not found\n");
    }
    close(client_fd);
}

int main(void) {
    setup_code_init();

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); return 1; }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
    if (listen(server_fd, BACKLOG) < 0) { perror("listen"); return 1; }

    printf("router_admin httpd listening on :%d\n", PORT);
    fflush(stdout);

    for (;;) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) { perror("accept"); continue; }
        printf("connection from %s\n", inet_ntoa(client_addr.sin_addr));
        handle_client(client_fd);
    }
    return 0;
}
