/*
 * Setup wizard -- follows the same step sequence as the original
 * wizard.asp (Welcome -> Operation Mode -> LAN -> WAN -> Wireless ->
 * Review), reverse-engineered from its form field names and JS function
 * names (saveClick_opmode/_lan/_wan/_wlan1, opModeClick, etc).
 *
 * Not a functional configurator yet -- each step shows live current
 * values (same flash_get-based reads as the Network/Wireless pages)
 * rather than editable values that get persisted, since the write path
 * is still blocked (see mibtool.c / README). It's a guided tour of
 * current config organized like the original wizard's flow, ending in a
 * review step that's explicit about not being wired up to Apply yet.
 */
#ifndef WIZARD_H
#define WIZARD_H
#include <stddef.h>

/* `step` is one of "", "mode", "lan", "wan", "wireless", "review" (""
 * meaning the welcome page, i.e. GET /wizard with no further path).
 * `code` is the `?code=` query param value (empty string if absent).
 * Every step past the welcome page requires a matching setup code (see
 * setupcode.h) -- if it doesn't match, a "enter the code" prompt is
 * rendered instead of the step's real content. */
void render_wizard_step(const char *step, const char *code, char *out, size_t out_size);

#endif
