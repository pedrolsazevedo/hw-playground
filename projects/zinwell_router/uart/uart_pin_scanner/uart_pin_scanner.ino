/*
 * Diagnostic tool: watches three candidate router UART pins at once, each
 * on its own separate ESP32-C3 GPIO (never shorted together), and reports
 * over USB whenever any of them changes level. This is plain digital-level
 * toggle detection, not UART decoding -- the goal is just to see which
 * physical pin is actually being driven by the router during boot, before
 * committing to a specific wiring for the real UART bridge sketch.
 *
 * Wiring (three separate wires, one router pin per ESP32 GPIO):
 *   Router pin 2 (GND) -> ESP32 GND
 *   Router pin 3        -> ESP32 GPIO4
 *   Router pin 4        -> ESP32 GPIO5
 *   Router pin 6        -> ESP32 GPIO6
 *
 * GPIO12-17 are reserved for this module's internal SPI flash -- do not
 * use those for anything, including this scanner.
 */
#define PIN_ROUTER3 4
#define PIN_ROUTER4 5
#define PIN_ROUTER6 6

struct WatchedPin {
    int gpio;
    const char *label;
    int lastState;
    unsigned long changeCount;
};

WatchedPin pins[] = {
    {PIN_ROUTER3, "router pin 3", -1, 0},
    {PIN_ROUTER4, "router pin 4", -1, 0},
    {PIN_ROUTER6, "router pin 6", -1, 0},
};
const int NUM_PINS = sizeof(pins) / sizeof(pins[0]);

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("\nUART pin scanner -- watching 3 router pins for activity");
    Serial.println("(digital-level toggle detection, not full UART decode)");

    for (int i = 0; i < NUM_PINS; i++) {
        pinMode(pins[i].gpio, INPUT);
        pins[i].lastState = digitalRead(pins[i].gpio);
        Serial.printf("  %s (GPIO%d): idle state = %d\n", pins[i].label, pins[i].gpio, pins[i].lastState);
    }
    Serial.println("Ready -- reboot the router now and watch for activity.\n");
}

void loop() {
    for (int i = 0; i < NUM_PINS; i++) {
        int state = digitalRead(pins[i].gpio);
        if (state != pins[i].lastState) {
            pins[i].lastState = state;
            pins[i].changeCount++;
            Serial.printf("[%lu ms] %s (GPIO%d) -> %d  (change #%lu)\n",
                          millis(), pins[i].label, pins[i].gpio, state, pins[i].changeCount);
        }
    }
}
