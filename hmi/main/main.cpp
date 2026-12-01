// =============================================================================
// Touch-screen HMI firmware entry point (Elecrow CrowPanel Advanced 10.1).
//   board::init()   panel, touch, backlight, LVGL task
//   ui::create()    the screens (shared with the PC simulator)
//   usblink         USB host link to the controller
// =============================================================================
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

#include "app/app.h"
#include "platform/board.h"
#include "platform/usb_link.h"
#include "ui/ui.h"

static uint32_t nowMs() { return (uint32_t)(esp_timer_get_time() / 1000); }

static void onLine(const char* line, size_t len) { app::onLine(line, len); }

// LVGL timer, runs in the LVGL task like the UI: received lines -> app state.
static void linkTimer(lv_timer_t*) { usblink::poll(onLine); }

extern "C" void app_main() {
    ESP_ERROR_CHECK(board::init());

    board::lock(0);
    app::init(usblink::send, nowMs);
    ui::create();
    lv_timer_create(linkTimer, 10, nullptr);
    board::unlock();

    board::setBacklight(100);
    usblink::start();
    ESP_LOGI("hmi", "started");
}
