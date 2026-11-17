#include "wizard.h"
#include <stdio.h>
#include <string.h>
#include "page.h"
#include "flashget.h"
#include "setupcode.h"

/* renders a "Welcome > Operation Mode > LAN > WAN > Wireless > Review" progress
 * bar into `out`, bolding whichever step matches `step_index` (0-4, or 5 for Review) */
static void write_steps_bar(char *out, size_t out_size, int step_index) {
    const char *arrow[5];
    const char *names[5] = {"Welcome", "Operation Mode", "LAN", "WAN", "Wireless"};
    char buf[5][40];
    for (int i = 0; i < 5; i++) {
        if (i == step_index) snprintf(buf[i], sizeof(buf[i]), "<b>%s</b>", names[i]);
        else snprintf(buf[i], sizeof(buf[i]), "%s", names[i]);
        arrow[i] = buf[i];
    }
    snprintf(out, out_size,
        "<div class=\"steps\">%s &raquo; %s &raquo; %s &raquo; %s &raquo; %s &raquo; %s</div>",
        arrow[0], arrow[1], arrow[2], arrow[3], arrow[4],
        step_index == 5 ? "<b>Review</b>" : "Review");
}

static const char *opmode_label(const char *mode) {
    if (strcmp(mode, "0") == 0) return "Gateway (Router)";
    if (strcmp(mode, "1") == 0) return "Access Point / Bridge";
    if (strcmp(mode, "2") == 0) return "Wireless ISP Client";
    if (strcmp(mode, "3") == 0) return "Gateway (PPPoE/PPTP variant)";
    if (strcmp(mode, "4") == 0) return "Wireless ISP Client (variant)";
    return "unknown";
}

static void render_welcome(const char *code, char *out, size_t out_size) {
    char nav[1600], steps[300];
    page_write_header(nav, sizeof(nav), "/wizard");
    write_steps_bar(steps, sizeof(steps), 0);

    int unlocked = setup_code_check(code);

    snprintf(out, out_size,
        "%s<h1>Setup Wizard</h1>%s"
        "<p>This walks through the same steps as the original firmware's "
        "setup wizard (Operation Mode, LAN, WAN, Wireless), redesigned to "
        "fit this UI's style.</p>"
        "<div class=\"note\">This wizard is currently a guided tour of your "
        "<b>current</b> settings, not an editor -- each step shows live values "
        "read from the device, but Apply isn't wired up yet (writes are still "
        "blocked on the licensing-gated <code>/bin/flash</code> CLI, see the "
        "System page and project README).</div>"
        "<p>Setup code (also printed to the serial console at startup): "
        "<b style=\"font-size:1.3em;letter-spacing:.1em\">%s</b></p>"
        "<form method=\"GET\" action=\"/wizard/mode\">"
        "<input type=\"text\" name=\"code\" placeholder=\"enter code\" value=\"%s\" "
        "style=\"padding:.5em;font-size:1em\">"
        "<button class=\"btn\" type=\"submit\">Start &gt;&gt;</button>"
        "</form>"
        "%s%s",
        nav, steps, setup_code_get(), code,
        unlocked ? "" : (code[0] ? "<p style=\"color:#c62828\">Wrong code.</p>" : ""),
        PAGE_FOOT);
}

/* every step past welcome starts by checking the code; if it doesn't
 * match, render a "enter the code" prompt instead of real content and
 * return 1, so the caller can skip its normal rendering */
static int require_code(const char *code, const char *nav, const char *steps, char *out, size_t out_size) {
    if (setup_code_check(code)) return 0;
    snprintf(out, out_size,
        "%s<h1>Locked</h1>%s"
        "<div class=\"note\">This step needs the setup code shown on the "
        "<a href=\"/wizard\">welcome page</a>.</div>"
        "<form method=\"GET\" action=\"\">"
        "<input type=\"text\" name=\"code\" placeholder=\"enter code\" "
        "style=\"padding:.5em;font-size:1em\">"
        "<button class=\"btn\" type=\"submit\">Unlock</button>"
        "</form>"
        "%s",
        nav, steps, PAGE_FOOT);
    return 1;
}

static void render_mode(const char *code, char *out, size_t out_size) {
    char nav[1600], steps[300];
    page_write_header(nav, sizeof(nav), "/wizard");
    write_steps_bar(steps, sizeof(steps), 1);
    if (require_code(code, nav, steps, out, out_size)) return;

    char op_mode[8] = "?";
    flash_get(NULL, "OP_MODE", op_mode, sizeof(op_mode));

    snprintf(out, out_size,
        "%s<h1>Operation Mode</h1>%s"
        "<table><tr><td>Current mode</td><td>%s (%s)</td></tr></table>"
        "<p>Gateway routes between LAN and WAN with NAT; Access Point/Bridge "
        "just joins LAN and WLAN together (what this unit is running now); "
        "Wireless ISP Client uses the radio itself as the WAN uplink.</p>"
        "<a class=\"btn secondary\" href=\"/wizard\">&lt;&lt; Back</a>"
        "<a class=\"btn\" href=\"/wizard/lan?code=%s\">Next &gt;&gt;</a>"
        "%s",
        nav, steps, op_mode, opmode_label(op_mode), code, PAGE_FOOT);
}

static void render_lan(const char *code, char *out, size_t out_size) {
    char nav[1600], steps[300];
    page_write_header(nav, sizeof(nav), "/wizard");
    write_steps_bar(steps, sizeof(steps), 2);
    if (require_code(code, nav, steps, out, out_size)) return;

    char ip[32]="?", mask[32]="?";
    flash_get(NULL, "IP_ADDR", ip, sizeof(ip));
    flash_get(NULL, "SUBNET_MASK", mask, sizeof(mask));

    snprintf(out, out_size,
        "%s<h1>LAN Setup</h1>%s"
        "<table>"
        "<tr><td>IP address</td><td>%s</td></tr>"
        "<tr><td>Subnet mask</td><td>%s</td></tr>"
        "</table>"
        "<a class=\"btn secondary\" href=\"/wizard/mode?code=%s\">&lt;&lt; Back</a>"
        "<a class=\"btn\" href=\"/wizard/wan?code=%s\">Next &gt;&gt;</a>"
        "%s",
        nav, steps, ip, mask, code, code, PAGE_FOOT);
}

static void render_wan(const char *code, char *out, size_t out_size) {
    char nav[1600], steps[300];
    page_write_header(nav, sizeof(nav), "/wizard");
    write_steps_bar(steps, sizeof(steps), 3);
    if (require_code(code, nav, steps, out, out_size)) return;

    char wan_dhcp[8]="?", wan_ip[32]="?", wan_mask[32]="?", wan_gw[32]="?";
    flash_get(NULL, "WAN_DHCP", wan_dhcp, sizeof(wan_dhcp));
    flash_get(NULL, "WAN_IP_ADDR", wan_ip, sizeof(wan_ip));
    flash_get(NULL, "WAN_SUBNET_MASK", wan_mask, sizeof(wan_mask));
    flash_get(NULL, "WAN_DEFAULT_GATEWAY", wan_gw, sizeof(wan_gw));

    snprintf(out, out_size,
        "%s<h1>WAN Setup</h1>%s"
        "<table>"
        "<tr><td>Mode</td><td>%s (0=static,1=dhcp-client,3=pppoe,4=pptp)</td></tr>"
        "<tr><td>IP address</td><td>%s</td></tr>"
        "<tr><td>Subnet mask</td><td>%s</td></tr>"
        "<tr><td>Gateway</td><td>%s</td></tr>"
        "</table>"
        "<a class=\"btn secondary\" href=\"/wizard/lan?code=%s\">&lt;&lt; Back</a>"
        "<a class=\"btn\" href=\"/wizard/wireless?code=%s\">Next &gt;&gt;</a>"
        "%s",
        nav, steps, wan_dhcp, wan_ip, wan_mask, wan_gw, code, code, PAGE_FOOT);
}

static void render_wireless_step(const char *code, char *out, size_t out_size) {
    char nav[1600], steps[300];
    page_write_header(nav, sizeof(nav), "/wizard");
    write_steps_bar(steps, sizeof(steps), 4);
    if (require_code(code, nav, steps, out, out_size)) return;

    char ssid[64]="?", channel[8]="?", encrypt[8]="?";
    flash_get("wlan0", "SSID", ssid, sizeof(ssid));
    flash_get("wlan0", "CHANNEL", channel, sizeof(channel));
    flash_get("wlan0", "ENCRYPT", encrypt, sizeof(encrypt));

    snprintf(out, out_size,
        "%s<h1>Wireless Setup</h1>%s"
        "<table>"
        "<tr><td>SSID</td><td>%s</td></tr>"
        "<tr><td>Channel</td><td>%s</td></tr>"
        "<tr><td>Encryption</td><td>%s</td></tr>"
        "</table>"
        "<a class=\"btn secondary\" href=\"/wizard/wan?code=%s\">&lt;&lt; Back</a>"
        "<a class=\"btn\" href=\"/wizard/review?code=%s\">Next &gt;&gt;</a>"
        "%s",
        nav, steps, ssid, channel, encrypt, code, code, PAGE_FOOT);
}

static void render_review(const char *code, char *out, size_t out_size) {
    char nav[1600], steps[300];
    page_write_header(nav, sizeof(nav), "/wizard");
    write_steps_bar(steps, sizeof(steps), 5);
    if (require_code(code, nav, steps, out, out_size)) return;

    char op_mode[8]="?", ip[32]="?", mask[32]="?", wan_dhcp[8]="?", wan_ip[32]="?";
    char ssid[64]="?", channel[8]="?";
    flash_get(NULL, "OP_MODE", op_mode, sizeof(op_mode));
    flash_get(NULL, "IP_ADDR", ip, sizeof(ip));
    flash_get(NULL, "SUBNET_MASK", mask, sizeof(mask));
    flash_get(NULL, "WAN_DHCP", wan_dhcp, sizeof(wan_dhcp));
    flash_get(NULL, "WAN_IP_ADDR", wan_ip, sizeof(wan_ip));
    flash_get("wlan0", "SSID", ssid, sizeof(ssid));
    flash_get("wlan0", "CHANNEL", channel, sizeof(channel));

    snprintf(out, out_size,
        "%s<h1>Review</h1>%s"
        "<table>"
        "<tr><th colspan=\"2\">Summary of current settings</th></tr>"
        "<tr><td>Operation mode</td><td>%s (%s)</td></tr>"
        "<tr><td>LAN</td><td>%s / %s</td></tr>"
        "<tr><td>WAN mode</td><td>%s</td></tr>"
        "<tr><td>WAN IP</td><td>%s</td></tr>"
        "<tr><td>Wireless SSID</td><td>%s (channel %s)</td></tr>"
        "</table>"
        "<div class=\"note\"><b>No changes have been made.</b> This wizard is "
        "read-only for now -- see the welcome step's note. When the write "
        "path is fixed, this is where an Apply button will go.</div>"
        "<a class=\"btn secondary\" href=\"/wizard/wireless?code=%s\">&lt;&lt; Back</a>"
        "<a class=\"btn\" href=\"/\">Finish</a>"
        "%s",
        nav, steps, op_mode, opmode_label(op_mode), ip, mask, wan_dhcp, wan_ip, ssid, channel, code, PAGE_FOOT);
}

void render_wizard_step(const char *step, const char *code, char *out, size_t out_size) {
    if (strcmp(step, "") == 0) render_welcome(code, out, out_size);
    else if (strcmp(step, "mode") == 0) render_mode(code, out, out_size);
    else if (strcmp(step, "lan") == 0) render_lan(code, out, out_size);
    else if (strcmp(step, "wan") == 0) render_wan(code, out, out_size);
    else if (strcmp(step, "wireless") == 0) render_wireless_step(code, out, out_size);
    else if (strcmp(step, "review") == 0) render_review(code, out, out_size);
    else render_welcome(code, out, out_size);
}
