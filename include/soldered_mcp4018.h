/**
 * @file soldered_mcp4018.h
 * @brief Public API for the soldered-mcp4018 component
 * @author Soldered Electronics
 */

#pragma once

#include "driver/i2c_types.h"
#include "esp_err.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Fixed 7-bit I2C address of the MCP4018 (not configurable on the chip) */
#define MCP4018_I2C_ADDR 0x2F

/** Wiper register is 7-bit: valid positions are 0..MCP4018_WIPER_MAX */
#define MCP4018_WIPER_MAX 127

/**
 * @brief End-to-end (A-to-B) resistance of the MCP4018 variant in use
 *
 * The chip's I2C protocol is identical across variants; only the full-scale
 * resistance differs between order codes. The caller must know which
 * variant is on the board and pass it to mcp4018_init().
 */
typedef enum {
    MCP4018_RESISTANCE_5K = 5000,
    MCP4018_RESISTANCE_10K = 10000,
    MCP4018_RESISTANCE_50K = 50000,
    MCP4018_RESISTANCE_100K = 100000,
} mcp4018_resistance_t;

/**
 * @brief MCP4018 device handle
 *
 * Owned by the caller (no heap allocation, no delete/deinit function). Zero
 * or stack-allocate it, then pass its address to mcp4018_init() before use.
 */
typedef struct {
    i2c_master_dev_handle_t dev;
    uint32_t total_resistance_ohms;
} mcp4018_t;

/**
 * @brief Initialize an MCP4018 device on the given I2C bus
 *
 * Attaches the device at the fixed I2C address (MCP4018_I2C_ADDR).
 *
 * @param[out] mcp4018              Device handle to initialize
 * @param[in]  bus                 I2C master bus handle the chip is attached to
 * @param[in]  total_resistance_ohms End-to-end resistance of the board's MCP4018 variant
 *                                  (5k/10k/50k/100k)
 *
 * @return ESP_OK on success, or an error from i2c_master_bus_add_device()
 */
esp_err_t mcp4018_init(mcp4018_t *mcp4018, i2c_master_bus_handle_t bus, mcp4018_resistance_t total_resistance_ohms);

/**
 * @brief Set the wiper position directly
 *
 * @param[in] mcp4018  Initialized device handle
 * @param[in] position Wiper position, 0..MCP4018_WIPER_MAX
 *
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if position is out of range
 */
esp_err_t mcp4018_set_wiper(mcp4018_t *mcp4018, uint8_t position);

/**
 * @brief Read back the current wiper position
 *
 * @param[in]  mcp4018      Initialized device handle
 * @param[out] out_position Receives the wiper position, 0..MCP4018_WIPER_MAX
 *
 * @return ESP_OK on success
 */
esp_err_t mcp4018_get_wiper(mcp4018_t *mcp4018, uint8_t *out_position);

/**
 * @brief Set the wiper to approximate a target W-to-B resistance
 *
 * Rounds to the nearest achievable wiper position; the actual resistance
 * set can be read back with mcp4018_get_resistance_ohms().
 *
 * @param[in] mcp4018         Initialized device handle
 * @param[in] resistance_ohms Target resistance in ohms, clamped to the
 *                            variant's valid range
 *
 * @return ESP_OK on success
 */
esp_err_t mcp4018_set_resistance_ohms(mcp4018_t *mcp4018, uint32_t resistance_ohms);

/**
 * @brief Read back the approximate W-to-B resistance for the current wiper position
 *
 * @param[in]  mcp4018             Initialized device handle
 * @param[out] out_resistance_ohms Receives the resistance in ohms
 *
 * @return ESP_OK on success
 */
esp_err_t mcp4018_get_resistance_ohms(mcp4018_t *mcp4018, uint32_t *out_resistance_ohms);

#ifdef __cplusplus
}
#endif
