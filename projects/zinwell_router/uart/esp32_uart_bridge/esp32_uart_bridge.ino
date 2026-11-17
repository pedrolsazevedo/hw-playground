/*
 * USB<->UART passthrough bridge for talking to the Zinwell ZWA-G120
 * router's console header from a PC serial terminal (e.g. esp_manager's
 * monitor command, or any terminal program) through this ESP32-C3.
 *
 * GPIO4/5/6 are used (not GPIO16/17 as in the original classic-ESP32
 * reference sketch) -- GPIO12-17 are reserved for this module's internal
 * SPI flash on the ESP32-C3 and must not be reused for other I/O. The C3
 * also has no Serial2; the second UART here is Serial1, remapped via the
 * GPIO matrix.
 *
 * Flash this BEFORE wiring anything to the router -- do the flash/reset
 * cycle with the board isolated on USB only, then connect the router
 * header afterward.
 *
 * Wiring (router's 6-pin UART header, 3.3V logic -- confirmed safe for
 * direct ESP32 connection, no level shifting needed):
 *   Router pin 2 (GND) -> ESP32 GND
 *   Router pin 3 (RX)  -> ESP32 GPIO5 (TX1)
 *   Router pin 6 (TX)  -> ESP32 GPIO6 (RX1) -- confirmed active pin on
 *                          this unit, NOT pin 4 as the header silkscreen/
 *                          earlier notes suggested
 *   Router pins 1 and 5 (5V / 3.3V rails) -- DO NOT CONNECT
 *
 * Two modes, no recompile needed to switch between them or to change baud:
 *
 * - Auto-sweep (default at boot): cycles through a list of candidate baud
 *   rates every SWEEP_WINDOW_MS, printing a "=== BAUD nnnn ===" marker
 *   before each window so readable text can be matched to the rate that
 *   produced it. Lets one router power-cycle cover every common rate
 *   without needing to reflash between attempts.
 * - Locked mode: send "baud:NNNN\n" over the USB serial connection (e.g.
 *   typing it into esp_manager's monitor) to stop sweeping and lock onto
 *   a specific rate for normal bidirectional use. Send "sweep\n" to go
 *   back to auto-sweep mode.
 */
#define ROUTER_RX_PIN 6  // ESP32 RX1 <- router TX
#define ROUTER_TX_PIN 5  // ESP32 TX1 -> router RX

const long CANDIDATE_BAUDS[] = {1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200, 230400};
const int NUM_CANDIDATES = sizeof(CANDIDATE_BAUDS) / sizeof(CANDIDATE_BAUDS[0]);
const unsigned long SWEEP_WINDOW_MS = 2500;

bool sweeping = true;
int sweep_index = 0;
unsigned long window_start_ms = 0;
long current_baud = 0;
String cmd_buf;

void begin_router_serial(long baud) {
    if (current_baud != 0) Serial1.end();
    Serial1.begin(baud, SERIAL_8N1, ROUTER_RX_PIN, ROUTER_TX_PIN);
    current_baud = baud;
    Serial.printf("\n=== BAUD %ld ===\n", baud);
}

void setup() {
    Serial.begin(115200);  // USB CDC to the PC -- independent of the router-side rate
    begin_router_serial(CANDIDATE_BAUDS[0]);
    window_start_ms = millis();
}

void handle_command(const String &cmd) {
    if (cmd.startsWith("baud:")) {
        long b = cmd.substring(5).toInt();
        if (b > 0) {
            sweeping = false;
            begin_router_serial(b);
            Serial.printf("[locked to %ld -- send 'sweep' to resume auto-sweep]\n", b);
        }
    } else if (cmd == "sweep") {
        sweeping = true;
        sweep_index = 0;
        begin_router_serial(CANDIDATE_BAUDS[sweep_index]);
        window_start_ms = millis();
        Serial.println("[auto-sweep resumed]");
    }
}

void loop() {
    if (sweeping && millis() - window_start_ms >= SWEEP_WINDOW_MS) {
        sweep_index = (sweep_index + 1) % NUM_CANDIDATES;
        begin_router_serial(CANDIDATE_BAUDS[sweep_index]);
        window_start_ms = millis();
    }

    if (Serial1.available()) Serial.write(Serial1.read());

    // Line-buffer everything from the PC: a complete line that's a known
    // command ("sweep" or "baud:NNNN") is consumed here; anything else is
    // forwarded to the router verbatim (including the newline) once the
    // line is complete. This is read-only-diagnostic-friendly (no need to
    // disambiguate a command from router-bound bytes character by
    // character) at the cost of line-buffering router-bound input instead
    // of passing it through immediately.
    while (Serial.available()) {
        char c = Serial.read();
        cmd_buf += c;
        if (c == '\n') {
            String line = cmd_buf;
            line.trim();
            if (line == "sweep" || line.startsWith("baud:")) {
                handle_command(line);
            } else {
                for (unsigned int i = 0; i < cmd_buf.length(); i++) Serial1.write(cmd_buf[i]);
            }
            cmd_buf = "";
        }
    }
}
