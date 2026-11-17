#include "page.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

static const char *PAGE_CSS =
    "<!doctype html><html><head><title>router_admin</title>"
    "<style>"
    "body{font-family:sans-serif;margin:0;background:#f4f4f4;color:#222}"
    "nav{background:#1a2b3c;padding:0 1em;display:flex;gap:0}"
    "nav a{color:#cfd8dc;text-decoration:none;padding:1em 1.2em;display:inline-block}"
    "nav a:hover,nav a.active{background:#28405a;color:#fff}"
    "main{padding:2em;max-width:800px;margin:0 auto}"
    "h1{margin-top:0}"
    "table{border-collapse:collapse;width:100%%;background:#fff;box-shadow:0 1px 3px rgba(0,0,0,.1)}"
    "td,th{border:1px solid #ddd;padding:8px 12px;text-align:left}"
    "th{background:#eee}"
    ".ok{color:#2e7d32;font-weight:bold}.bad{color:#c62828;font-weight:bold}"
    ".note{background:#fff3cd;border:1px solid #ffe08a;padding:.8em 1em;border-radius:4px;margin-bottom:1em}"
    ".btn{display:inline-block;background:#1a2b3c;color:#fff;text-decoration:none;padding:.6em 1.4em;"
    "border-radius:4px;margin-top:1em;margin-right:.5em;border:none;font-size:1em;cursor:pointer}"
    ".btn:hover{background:#28405a}"
    ".btn.secondary{background:#888}.btn.secondary:hover{background:#666}"
    ".steps{margin-bottom:1.5em;color:#777}"
    ".steps b{color:#1a2b3c}"
    "</style></head><body>";

/* {path, label} -- add new sections here, nothing else needs to change */
static const char *NAV_ITEMS[][2] = {
    {"/", "Dashboard"},
    {"/network", "Network"},
    {"/wireless", "Wireless"},
    {"/firewall", "Firewall"},
    {"/advanced", "Advanced"},
    {"/system", "System"},
    {"/wizard", "Wizard"},
};
#define NAV_ITEM_COUNT (sizeof(NAV_ITEMS) / sizeof(NAV_ITEMS[0]))

const char *PAGE_FOOT = "</main></body></html>";

/* snprintf's return value can exceed the buffer size on truncation; clamp
 * so `out_size - used` never underflows (size_t is unsigned). */
static size_t append(char *out, size_t out_size, size_t used, const char *fmt, ...) {
    if (used >= out_size) return used;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(out + used, out_size - used, fmt, ap);
    va_end(ap);
    if (n < 0) return used;
    size_t written = (size_t)n;
    return (written > out_size - used) ? out_size : used + written;
}

void page_write_header(char *out, size_t out_size, const char *active) {
    size_t used = 0;
    used = append(out, out_size, used, "%s", PAGE_CSS);
    used = append(out, out_size, used, "%s", "<nav>");
    for (size_t i = 0; i < NAV_ITEM_COUNT; i++) {
        int is_active = (strcmp(active, NAV_ITEMS[i][0]) == 0);
        used = append(out, out_size, used, "<a href=\"%s\"%s>%s</a>",
            NAV_ITEMS[i][0], is_active ? " class=\"active\"" : "", NAV_ITEMS[i][1]);
    }
    append(out, out_size, used, "%s", "</nav><main>");
}
