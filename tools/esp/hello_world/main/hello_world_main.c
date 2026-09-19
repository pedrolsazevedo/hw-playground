/*
 * SPDX-FileCopyrightText: 2010-2022 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 *
 * Board status dump: chip info, flash, heap, reset reason, MAC, uptime, GPIO levels.
 */

#include <stdio.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"
#include "esp_mac.h"
#include "esp_idf_version.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "driver/gpio.h"
#include "soc/soc_caps.h"

static const char *reset_reason_str(esp_reset_reason_t reason)
{
    switch (reason) {
        case ESP_RST_POWERON:   return "power-on";
        case ESP_RST_EXT:       return "external pin";
        case ESP_RST_SW:        return "software (esp_restart)";
        case ESP_RST_PANIC:     return "exception/panic";
        case ESP_RST_INT_WDT:   return "interrupt watchdog";
        case ESP_RST_TASK_WDT:  return "task watchdog";
        case ESP_RST_WDT:       return "other watchdog";
        case ESP_RST_DEEPSLEEP: return "wake from deep sleep";
        case ESP_RST_BROWNOUT:  return "brownout";
        case ESP_RST_SDIO:      return "SDIO";
        case ESP_RST_USB:       return "USB peripheral";
        case ESP_RST_JTAG:      return "JTAG";
        default:                return "unknown";
    }
}

static void print_gpio_dump(void)
{
    printf("\n--- GPIO levels (raw register read, all pins 0-%d) ---\n", SOC_GPIO_PIN_COUNT - 1);
    printf("Note: GPIO11-17 are wired to embedded SPI flash; GPIO18/19 are the native\n");
    printf("USB D-/D+ lines used for this console. Reading their level is safe (no\n");
    printf("config change), but the value is meaningless as general-purpose I/O.\n");
    for (int pin = 0; pin < SOC_GPIO_PIN_COUNT; pin++) {
        if (!GPIO_IS_VALID_GPIO(pin)) {
            continue;
        }
        int level = gpio_get_level((gpio_num_t)pin);
        const char *note = "";
        if (pin >= 11 && pin <= 17) note = "  (SPI flash pin)";
        else if (pin == 18 || pin == 19) note = "  (USB D-/D+, this console)";
        else if (pin == 8 || pin == 9 || pin == 2) note = "  (strapping pin)";
        printf("  GPIO%-2d = %d%s\n", pin, level, note);
    }
}

void app_main(void)
{
    printf("\n========== BOARD STATUS DUMP ==========\n");

    printf("\n--- ESP-IDF ---\n");
    printf("IDF version: %s\n", esp_get_idf_version());

    printf("\n--- Chip ---\n");
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    unsigned major_rev = chip_info.revision / 100;
    unsigned minor_rev = chip_info.revision % 100;
    printf("Target:      %s\n", CONFIG_IDF_TARGET);
    printf("Cores:       %d\n", chip_info.cores);
    printf("Revision:    v%u.%u\n", major_rev, minor_rev);
    printf("Features:    %s%s%s%s\n",
           (chip_info.features & CHIP_FEATURE_WIFI_BGN) ? "WiFi " : "",
           (chip_info.features & CHIP_FEATURE_BT) ? "BT " : "",
           (chip_info.features & CHIP_FEATURE_BLE) ? "BLE " : "",
           (chip_info.features & CHIP_FEATURE_IEEE802154) ? "802.15.4 " : "");
#if CONFIG_IDF_TARGET_ESP32C3
    /* esp32c3's chip_info.c never sets CHIP_FEATURE_EMB_FLASH (unlike esp32/s2/c2),
       so that bit can't be used to tell embedded vs. external flash on this target. */
    printf("Flash type:  embedded/external not reported by esp_chip_info on esp32c3\n");
#else
    printf("Flash type:  %s\n", (chip_info.features & CHIP_FEATURE_EMB_FLASH) ? "embedded" : "external");
#endif

    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    printf("MAC (WiFi):  %02X:%02X:%02X:%02X:%02X:%02X\n",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    printf("\n--- Flash ---\n");
    uint32_t flash_size = 0;
    if (esp_flash_get_size(NULL, &flash_size) == ESP_OK) {
        printf("Size:        %" PRIu32 " MB\n", flash_size / (1024 * 1024));
    } else {
        printf("Size:        <failed to read>\n");
    }

    printf("\n--- Reset ---\n");
    printf("Reason:      %s\n", reset_reason_str(esp_reset_reason()));

    printf("\n--- Heap ---\n");
    printf("Free now:        %" PRIu32 " bytes\n", esp_get_free_heap_size());
    printf("Free minimum:    %" PRIu32 " bytes\n", esp_get_minimum_free_heap_size());
    printf("Largest block:   %u bytes\n", heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT));

    printf("\n--- Uptime ---\n");
    printf("Since boot:  %lld ms\n", esp_timer_get_time() / 1000);

    print_gpio_dump();

    printf("\n========== END OF DUMP ==========\n");

    for (int i = 10; i >= 0; i--) {
        printf("Re-dumping in %d seconds...\n", i);
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
    esp_restart();
}
