#include "board.h"

#include <initializer_list>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "esp_ldo_regulator.h"
#include "esp_lcd_ek79007.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch_gt911.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"

namespace board {

static const char* TAG = "board";

static constexpr int H_RES = 1024, V_RES = 600, BPP = 16;
static constexpr int PIN_I2C_SDA = 45, PIN_I2C_SCL = 46;
static constexpr int PIN_TOUCH_RST = 40, PIN_TOUCH_INT = 42;
static constexpr int PIN_BACKLIGHT = 31;
static constexpr int BACKLIGHT_HZ = 30000;

static esp_ldo_channel_handle_t s_ldo3, s_ldo4;
static i2c_master_bus_handle_t s_i2c;
static esp_lcd_touch_handle_t s_touch;
static esp_lcd_dsi_bus_handle_t s_dsi;
static esp_lcd_panel_io_handle_t s_dbi;
static esp_lcd_panel_handle_t s_panel;
static lv_display_t* s_disp;

#define CHECK(x) do { esp_err_t e_ = (x); if (e_ != ESP_OK) { ESP_LOGE(TAG, "%s: %s", #x, esp_err_to_name(e_)); return e_; } } while (0)

static esp_err_t power() {
    // LDO3 2.5 V (IO domain), LDO4 3.3 V (panel)
    esp_ldo_channel_config_t c3 = {}; c3.chan_id = 3; c3.voltage_mv = 2500;
    esp_ldo_channel_config_t c4 = {}; c4.chan_id = 4; c4.voltage_mv = 3300;
    CHECK(esp_ldo_acquire_channel(&c3, &s_ldo3));
    CHECK(esp_ldo_acquire_channel(&c4, &s_ldo4));
    return ESP_OK;
}

static esp_err_t i2c() {
    i2c_master_bus_config_t c = {};
    c.i2c_port = 0;
    c.sda_io_num = (gpio_num_t)PIN_I2C_SDA;
    c.scl_io_num = (gpio_num_t)PIN_I2C_SCL;
    c.clk_source = I2C_CLK_SRC_DEFAULT;
    c.glitch_ignore_cnt = 7;
    c.flags.enable_internal_pullup = true;
    return i2c_new_master_bus(&c, &s_i2c);
}

static esp_err_t touch() {
    esp_lcd_panel_io_i2c_config_t io = {};
    io.dev_addr = ESP_LCD_TOUCH_IO_I2C_GT911_ADDRESS;
    io.control_phase_bytes = 1;
    io.dc_bit_offset = 0;
    io.lcd_cmd_bits = 16;
    io.flags.disable_control_phase = 1;
    io.scl_speed_hz = 400000;

    esp_lcd_touch_config_t tc = {};
    tc.x_max = H_RES;
    tc.y_max = V_RES;
    tc.rst_gpio_num = (gpio_num_t)PIN_TOUCH_RST;
    tc.int_gpio_num = (gpio_num_t)PIN_TOUCH_INT;
    tc.levels.reset = 0;
    tc.levels.interrupt = 0;

    esp_lcd_panel_io_handle_t h = nullptr;
    // The GT911 answers on one of two addresses depending on the reset sequence.
    for (uint16_t addr : {(uint16_t)ESP_LCD_TOUCH_IO_I2C_GT911_ADDRESS, (uint16_t)ESP_LCD_TOUCH_IO_I2C_GT911_ADDRESS_BACKUP}) {
        io.dev_addr = addr;
        tc.driver_data = (void*)&io.dev_addr;
        if (esp_lcd_new_panel_io_i2c(s_i2c, &io, &h) != ESP_OK) continue;
        if (esp_lcd_touch_new_i2c_gt911(h, &tc, &s_touch) == ESP_OK) return ESP_OK;
    }
    return ESP_FAIL;
}

static esp_err_t backlightInit() {
    ledc_timer_config_t t = {};
    t.speed_mode = LEDC_LOW_SPEED_MODE;
    t.duty_resolution = LEDC_TIMER_11_BIT;
    t.timer_num = LEDC_TIMER_0;
    t.freq_hz = BACKLIGHT_HZ;
    t.clk_cfg = LEDC_USE_PLL_DIV_CLK;
    CHECK(ledc_timer_config(&t));
    ledc_channel_config_t ch = {};
    ch.gpio_num = PIN_BACKLIGHT;
    ch.speed_mode = LEDC_LOW_SPEED_MODE;
    ch.channel = LEDC_CHANNEL_0;
    ch.timer_sel = LEDC_TIMER_0;
    ch.duty = 0;
    return ledc_channel_config(&ch);
}

esp_err_t setBacklight(uint32_t pct) {
    if (pct > 100) pct = 100;
    uint32_t duty = pct ? pct * 18 + 200 : 0;          // maker's curve, 11-bit duty
    CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty));
    return ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

static esp_err_t panel() {
    esp_lcd_dsi_bus_config_t bus = {};
    bus.bus_id = 0;
    bus.num_data_lanes = 2;
    bus.phy_clk_src = MIPI_DSI_PHY_CLK_SRC_DEFAULT;
    bus.lane_bit_rate_mbps = 900;
    CHECK(esp_lcd_new_dsi_bus(&bus, &s_dsi));

    esp_lcd_dbi_io_config_t dbi = {};
    dbi.virtual_channel = 0;
    dbi.lcd_cmd_bits = 8;
    dbi.lcd_param_bits = 8;
    CHECK(esp_lcd_new_panel_io_dbi(s_dsi, &dbi, &s_dbi));

    esp_lcd_dpi_panel_config_t dpi = {};
    dpi.dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT;
    dpi.dpi_clock_freq_mhz = 51;
    dpi.virtual_channel = 0;
    dpi.pixel_format = LCD_COLOR_PIXEL_FORMAT_RGB565;
    dpi.num_fbs = 1;
    dpi.video_timing.h_size = H_RES;
    dpi.video_timing.v_size = V_RES;
    dpi.video_timing.hsync_back_porch = 160;
    dpi.video_timing.hsync_pulse_width = 70;
    dpi.video_timing.hsync_front_porch = 160;
    dpi.video_timing.vsync_back_porch = 23;
    dpi.video_timing.vsync_pulse_width = 10;
    dpi.video_timing.vsync_front_porch = 12;
    dpi.flags.use_dma2d = true;

    ek79007_vendor_config_t vendor = {};
    vendor.mipi_config.dsi_bus = s_dsi;
    vendor.mipi_config.dpi_config = &dpi;

    esp_lcd_panel_dev_config_t dev = {};
    dev.reset_gpio_num = -1;
    dev.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    dev.bits_per_pixel = BPP;
    dev.vendor_config = &vendor;
    CHECK(esp_lcd_new_panel_ek79007(s_dbi, &dev, &s_panel));
    CHECK(esp_lcd_panel_reset(s_panel));
    return esp_lcd_panel_init(s_panel);
}

static esp_err_t lvgl() {
    lvgl_port_cfg_t pc = {};
    pc.task_priority = configMAX_PRIORITIES - 4;
    pc.task_stack = 16384;
    pc.task_affinity = -1;
    pc.task_max_sleep_ms = 10;
    pc.timer_period_ms = 5;
    CHECK(lvgl_port_init(&pc));

    lvgl_port_display_cfg_t dc = {};
    dc.io_handle = s_dbi;
    dc.panel_handle = s_panel;
    dc.control_handle = s_panel;
    dc.buffer_size = H_RES * V_RES;          // pixels: one full frame
    dc.double_buffer = true;
    dc.hres = H_RES;
    dc.vres = V_RES;
    dc.color_format = LV_COLOR_FORMAT_RGB565;
    dc.flags.buff_spiram = true;
    dc.flags.sw_rotate = true;
    dc.flags.swap_bytes = true;

    lvgl_port_display_dsi_cfg_t dsi = {};
    s_disp = lvgl_port_add_disp_dsi(&dc, &dsi);
    if (!s_disp) return ESP_FAIL;

    lvgl_port_touch_cfg_t tc = {};
    tc.disp = s_disp;
    tc.handle = s_touch;
    return lvgl_port_add_touch(&tc) ? ESP_OK : ESP_FAIL;
}

esp_err_t init() {
    CHECK(power());
    CHECK(i2c());
    CHECK(touch());
    CHECK(backlightInit());
    CHECK(panel());
    CHECK(lvgl());
    return ESP_OK;
}

bool lock(uint32_t timeout_ms) { return lvgl_port_lock(timeout_ms); }
void unlock() { lvgl_port_unlock(); }

} // namespace board
