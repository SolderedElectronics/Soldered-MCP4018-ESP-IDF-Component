/**
 * @file soldered_mcp4018.c
 * @brief Implementation for the soldered-mcp4018 component
 * @author Soldered Electronics
 */

#include "soldered_mcp4018.h"
#include "driver/i2c_master.h"

// Datasheet typical wiper resistance (R_W), added in series at any position.
#define MCP4018_WIPER_RESISTANCE_OHMS 75

// -1 disables the driver's timeout instead of extending it, which lets
// i2c_master_transmit()/receive() spin forever on a busy bus and starve the
// idle task until the watchdog fires. Keep this bounded.
#define MCP4018_I2C_TIMEOUT_MS 1000

esp_err_t mcp4018_init(mcp4018_t *mcp4018, i2c_master_bus_handle_t bus, mcp4018_resistance_t total_resistance_ohms)
{
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MCP4018_I2C_ADDR,
        .scl_speed_hz = 400000,
    };

    mcp4018->total_resistance_ohms = (uint32_t)total_resistance_ohms;
    return i2c_master_bus_add_device(bus, &dev_cfg, &mcp4018->dev);
}

esp_err_t mcp4018_set_wiper(mcp4018_t *mcp4018, uint8_t position)
{
    if (position > MCP4018_WIPER_MAX) {
        return ESP_ERR_INVALID_ARG;
    }

    // The MCP4018 has a single volatile register: one write byte is the
    // whole transaction, no command/pointer byte precedes it.
    return i2c_master_transmit(mcp4018->dev, &position, 1, MCP4018_I2C_TIMEOUT_MS);
}

esp_err_t mcp4018_get_wiper(mcp4018_t *mcp4018, uint8_t *out_position)
{
    uint8_t data;
    esp_err_t err = i2c_master_receive(mcp4018->dev, &data, 1, MCP4018_I2C_TIMEOUT_MS);

    if (err != ESP_OK) {
        return err;
    }

    *out_position = data & MCP4018_WIPER_MAX;
    return ESP_OK;
}

esp_err_t mcp4018_set_resistance_ohms(mcp4018_t *mcp4018, uint32_t resistance_ohms)
{
    // Datasheet: R_WB(D) = (D / 127) * R_AB + R_W. Solve for D and round to
    // the nearest step, clamping to the achievable range.
    if (resistance_ohms <= MCP4018_WIPER_RESISTANCE_OHMS) {
        return mcp4018_set_wiper(mcp4018, 0);
    }

    uint32_t span_ohms = resistance_ohms - MCP4018_WIPER_RESISTANCE_OHMS;
    uint32_t position = (span_ohms * MCP4018_WIPER_MAX + mcp4018->total_resistance_ohms / 2) /
                        mcp4018->total_resistance_ohms;

    if (position > MCP4018_WIPER_MAX) {
        position = MCP4018_WIPER_MAX;
    }

    return mcp4018_set_wiper(mcp4018, (uint8_t)position);
}

esp_err_t mcp4018_get_resistance_ohms(mcp4018_t *mcp4018, uint32_t *out_resistance_ohms)
{
    uint8_t position;
    esp_err_t err = mcp4018_get_wiper(mcp4018, &position);

    if (err != ESP_OK) {
        return err;
    }

    *out_resistance_ohms =
        MCP4018_WIPER_RESISTANCE_OHMS + (position * mcp4018->total_resistance_ohms) / MCP4018_WIPER_MAX;
    return ESP_OK;
}
