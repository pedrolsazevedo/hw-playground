/*
 * Read-only helper for pulling live MIB values via `/bin/flash get`. This
 * is deliberately READ-ONLY -- `flash set` is what we found gets silently
 * gated once LICENCA drops to 0 (see mibtool.c's top comment and the
 * project README), so writes go through /goform/formSaveConfig instead
 * (see saveconfig.c). Reads via `flash get` have been reliable throughout
 * this investigation and give us complete, correctly-formatted values
 * (IPs, per-wlan fields, etc.) without needing to hand-map every byte
 * offset in the raw MIB block ourselves.
 */
#ifndef FLASHGET_H
#define FLASHGET_H

/* Runs `flash get [wlan_iface] mib_name` and returns the value (the part
 * after "MIB_NAME=", with surrounding quotes stripped), written into `out`
 * (size `out_size`). `wlan_iface` may be NULL for non-wlan MIBs. Returns 0
 * on success, -1 if the command failed or produced no parseable output. */
int flash_get(const char *wlan_iface, const char *mib_name, char *out, unsigned int out_size);

#endif
