/*
 * ESP32 bridge implementing OpenOCD's `remote_bitbang` wire protocol over
 * WiFi/TCP. The ESP32 only toggles/samples a handful of GPIO pins on simple
 * ASCII commands — all SWD protocol logic and the MSP432-specific flash
 * algorithm live in OpenOCD itself (see openocd_esp32_remote_bitbang.cfg),
 * not here. This exists to recover an MSP432P401R LaunchPad whose onboard
 * XDS110 debug probe is dead, by driving the target's SWD pins directly.
 *
 * Protocol (one command byte in, occasionally one response byte out):
 *   '0'-'7'  JTAG bit: value-'0' encodes (tck<<2)|(tms<<1)|tdi   [unused in SWD-only mode]
 *   'R'      sample JTAG TDO, reply '0' or '1'                  [unused in SWD-only mode]
 *   'r','s','t','u'  reset: (value-'r') encodes (trst<<1)|srst  -- only srst bit is wired
 *   'd','e','f','g'  SWD write: (value-'d') encodes (swclk<<1)|swdio
 *   'c'      sample SWDIO, reply '0' or '1'
 *   'O'      drive SWDIO as output
 *   'o'      release SWDIO to input (tristate, for host-to-target turnaround)
 *   'B','b'  blink LED on/off (mapped to the onboard LED, purely cosmetic)
 *   'Z','z'  sleep 1ms / 1us
 *   'Q'      quit — close this client connection
 */
#include <WiFi.h>
#include "wifi_config.h"

// Wiring to the MSP432P401R target's own SWD pins (NOT the dead XDS110 chip).
// Update these once continuity-testing confirms the physical pin locations.
// This board is an ESP32-C3 (max GPIO21) -- these are NOT the same pin
// numbers as a classic ESP32 DevKitV1.
#define PIN_SWCLK 4
#define PIN_SWDIO 5
#define PIN_SRST  6
#define PIN_LED   8

WiFiServer server(BITBANG_PORT);
WiFiClient client;

static bool swdioIsOutput = true;

static void setSwdioOutput(bool isOutput) {
    swdioIsOutput = isOutput;
    pinMode(PIN_SWDIO, isOutput ? OUTPUT : INPUT);
}

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("\nESP32 remote_bitbang bridge for MSP432 SWD recovery");

    pinMode(PIN_SWCLK, OUTPUT);
    digitalWrite(PIN_SWCLK, LOW);
    // Default SWDIO to input (tristate) rather than a driven output -- safe
    // to touch/probe by hand this way. OpenOCD explicitly sends 'O' before
    // it ever needs to drive this pin, so protocol behavior is unaffected.
    setSwdioOutput(false);
    pinMode(PIN_SRST, OUTPUT);
    digitalWrite(PIN_SRST, HIGH); // active-low target reset, idle high (not asserted)
    pinMode(PIN_LED, OUTPUT);

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false); // avoids the WPA handshake timeouts seen on this network before
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.printf("Connecting to WiFi \"%s\"", WIFI_SSID);
    while (WiFi.status() != WL_CONNECTED) {
        delay(300);
        Serial.print(".");
    }
    Serial.printf("\nConnected. IP: %s\n", WiFi.localIP().toString().c_str());

    server.begin();
    server.setNoDelay(true);
    Serial.printf("remote_bitbang server listening on port %d\n", BITBANG_PORT);
    Serial.println("Point OpenOCD at this IP with remote_bitbang_host / remote_bitbang_port.");
}

static void handleCommand(char cmd) {
    if (cmd >= '0' && cmd <= '7') {
        // JTAG bit write — not used for SWD-only operation, but handled for completeness.
        return;
    }

    if (cmd == 'R') {
        client.write('0');
        return;
    }

    if (cmd >= 'r' && cmd <= 'u') {
        int bits = cmd - 'r';
        bool srst = bits & 0x1;
        digitalWrite(PIN_SRST, srst ? LOW : HIGH); // srst asserted = drive target reset low
        return;
    }

    if (cmd >= 'd' && cmd <= 'g') {
        int bits = cmd - 'd';
        bool swclk = bits & 0x2;
        bool swdio = bits & 0x1;
        if (swdioIsOutput) {
            digitalWrite(PIN_SWDIO, swdio ? HIGH : LOW);
        }
        digitalWrite(PIN_SWCLK, swclk ? HIGH : LOW);
        return;
    }

    if (cmd == 'c') {
        client.write(digitalRead(PIN_SWDIO) ? '1' : '0');
        return;
    }

    if (cmd == 'O') {
        setSwdioOutput(true);
        return;
    }
    if (cmd == 'o') {
        setSwdioOutput(false);
        return;
    }

    if (cmd == 'B') {
        digitalWrite(PIN_LED, HIGH);
        return;
    }
    if (cmd == 'b') {
        digitalWrite(PIN_LED, LOW);
        return;
    }

    if (cmd == 'Z') {
        delay(1);
        return;
    }
    if (cmd == 'z') {
        delayMicroseconds(1);
        return;
    }

    if (cmd == 'Q') {
        client.stop();
        return;
    }
}

static void releaseToSafeState() {
    setSwdioOutput(false); // tristate -- never leave it driven with no client attached
    digitalWrite(PIN_SWCLK, LOW);
    digitalWrite(PIN_SRST, HIGH); // not asserted
}

void loop() {
    if (!client || !client.connected()) {
        static bool wasConnected = false;
        if (wasConnected) {
            Serial.println("OpenOCD client disconnected, releasing pins");
            releaseToSafeState();
        }
        wasConnected = false;

        WiFiClient incoming = server.available();
        if (incoming) {
            client = incoming;
            client.setNoDelay(true);
            wasConnected = true;
            Serial.println("OpenOCD client connected");
        }
        return;
    }

    while (client.available()) {
        char cmd = client.read();
        handleCommand(cmd);
    }
}
