/*
 * One-time setup code, generated fresh each time httpd starts. Gates the
 * wizard's configuration steps so a random device on the (currently open,
 * unencrypted) WiFi can't casually walk through setup without having
 * actually been shown the code -- shown on the wizard welcome page to
 * whoever's already connected, and also printed to the serial console
 * (ttyS0) at startup for a genuinely separate, physical-access-only
 * channel, for anyone who wants stronger guarantees than "whoever's on
 * the WiFi right now".
 *
 * Threat model note: since the code is shown to anyone who reaches the
 * wizard page over the (open) WiFi, it mainly prevents accidental or
 * automated completion of setup, not a deliberate attacker already in
 * WiFi range -- the serial-console channel is the one that actually
 * requires physical access to the device.
 *
 * Verification is done via a `?code=` query parameter carried forward
 * through the wizard's Back/Next links (no cookie/session support in
 * this server yet) -- simple but means the code is visible in the URL;
 * acceptable for now since nothing the wizard gates actually persists
 * changes yet (see wizard.c).
 */
#ifndef SETUPCODE_H
#define SETUPCODE_H

#define SETUP_CODE_LEN 6

/* Generates the process-lifetime setup code from /dev/urandom and prints
 * it to stdout and to /dev/ttyS0 (best-effort; failure to open the
 * serial port is not fatal). Call once at startup. */
void setup_code_init(void);

/* Returns the generated code (SETUP_CODE_LEN chars + NUL), valid for the
 * life of the process. */
const char *setup_code_get(void);

/* Returns 1 if `candidate` matches the generated code, 0 otherwise. */
int setup_code_check(const char *candidate);

#endif
