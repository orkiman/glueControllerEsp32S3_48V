#pragma once
// =============================================================================
// Elecrow CrowPanel Advanced 10.1 (ESP32-P4, board V1.2): power, I2C, GT911
// touch, EK79007 MIPI-DSI panel (1024 x 600, RGB565), backlight and the LVGL
// port.  Pins, panel timings and LVGL port settings are those of the maker's
// LVGL example (Lesson09-LVGL_Lighting_Control, V1.2).
// =============================================================================
#include <stdint.h>
#include "esp_err.h"

namespace board {

esp_err_t init();                      // everything above; LVGL task running afterwards
esp_err_t setBacklight(uint32_t pct);  // 0..100

// LVGL is not thread safe: wrap every LVGL call made outside LVGL callbacks.
bool lock(uint32_t timeout_ms = 0);
void unlock();

} // namespace board
