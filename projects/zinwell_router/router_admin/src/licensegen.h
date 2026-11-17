/*
 * Embedded license-file generator -- C port of firmware_dumps/analysis/
 * generate_license.py, itself a reimplementation of APLicGen.jar's
 * APRouter61.generateLicense()/encodeLicense() (decompiled earlier this
 * session). Produces the same license .dat file the original Java GUI
 * tool would, for a given MAC address, entirely on-device -- no Python/
 * Docker/openssl needed, since the MD5-crypt step uses the router's own
 * libcrypt crypt() (verified byte-identical to openssl's output).
 */
#ifndef LICENSEGEN_H
#define LICENSEGEN_H

#define LICENSEGEN_OUTPUT_LEN 17923  /* == APROUTER61_TEMPLATE_LEN */

/* `mac_hex` must be exactly 12 hex chars (e.g. "00059E80BEF7"). Writes
 * LICENSEGEN_OUTPUT_LEN bytes into `out`. Returns 0 on success, -1 on
 * invalid input. */
int licensegen_generate(const char *mac_hex, unsigned char *out);

#endif
