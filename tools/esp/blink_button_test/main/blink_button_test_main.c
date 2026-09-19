/*
 * Onboard-only test: blinks an LED on GPIO8 (common onboard LED pin on
 * ESP32-C3 dev boards; if your board has no LED there it's simply a no-op
 * output pin) and reports BOOT button (GPIO9) presses over serial.
 *
 * No external wiring required - uses only what's already on the board.
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

#define LED_GPIO    GPIO_NUM_8
#define BUTTON_GPIO GPIO_NUM_9

void app_main(void)
{
    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);

    gpio_reset_pin(BUTTON_GPIO);
    gpio_set_direction(BUTTON_GPIO, GPIO_MODE_INPUT);
    gpio_pullup_en(BUTTON_GPIO);   // BOOT button pulls low when pressed

    printf("Blink + BOOT button test running.\n");
    printf("LED on GPIO%d, BOOT button on GPIO%d (active low)\n", LED_GPIO, BUTTON_GPIO);

    bool led_on = false;
    bool last_button_state = true; // not pressed (pulled up)

    while (1) {
        led_on = !led_on;
        gpio_set_level(LED_GPIO, led_on);
        printf("LED %s\n", led_on ? "ON" : "OFF");

        // Poll the button for ~500ms between LED toggles, so presses aren't missed
        for (int i = 0; i < 25; i++) {
            bool button_state = gpio_get_level(BUTTON_GPIO);
            if (button_state != last_button_state) {
                printf("BOOT button %s\n", button_state ? "released" : "pressed");
                last_button_state = button_state;
            }
            vTaskDelay(20 / portTICK_PERIOD_MS);
        }
    }
}
