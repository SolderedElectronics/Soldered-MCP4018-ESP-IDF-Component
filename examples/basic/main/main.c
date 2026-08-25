/**
 * @file main.c
 * @brief Basic usage example for the soldered-mcp4018 component
 * @author Soldered Electronics
 */

#include <inttypes.h>
#include <stdio.h>

#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soldered_mcp4018.h"

// Adjust to whatever GPIOs the chip is wired to on your board.
#define I2C_SDA_GPIO 8
#define I2C_SCL_GPIO 9

// Set to the resistance variant printed on your board (5k/10k/50k/100k).
#define MCP4018_VARIANT MCP4018_RESISTANCE_5K

void app_main(void)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = -1,
        .sda_io_num = I2C_SDA_GPIO,
        .scl_io_num = I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus));

    mcp4018_t mcp4018;
    esp_err_t err = mcp4018_init(&mcp4018, bus, MCP4018_VARIANT);

    if (err != ESP_OK) {
        printf("mcp4018_init failed: %s\n", esp_err_to_name(err));
        return;
    }

    while (1) {
        for (uint8_t position = 0; position <= MCP4018_WIPER_MAX; position += 16) {
            err = mcp4018_set_wiper(&mcp4018, position);

            if (err != ESP_OK) {
                printf("mcp4018_set_wiper failed: %s\n", esp_err_to_name(err));
                continue;
            }

            uint32_t resistance_ohms;
            err = mcp4018_get_resistance_ohms(&mcp4018, &resistance_ohms);

            if (err == ESP_OK) {
                printf("wiper: %u, resistance: %" PRIu32 " ohm\n", position, resistance_ohms);
            } else {
                printf("mcp4018_get_resistance_ohms failed: %s\n", esp_err_to_name(err));
            }

            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}
