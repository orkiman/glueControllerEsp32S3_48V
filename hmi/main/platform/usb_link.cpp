#include "usb_link.h"

#include <atomic>
#include <string.h>

#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/stream_buffer.h"
#include "freertos/task.h"
#include "usb/cdc_acm_host.h"
#include "usb/usb_host.h"

namespace usblink {

static const char* TAG = "usblink";

static constexpr uint16_t VID = 0x303A;          // Espressif
static constexpr uint16_t PID = 0x1001;          // USB Serial/JTAG (ESP32-S3)
static constexpr size_t LINE_CAP = 8192;          // a full pattern event fits

static StreamBufferHandle_t s_rx;
static std::atomic<cdc_acm_dev_hdl_t> s_dev{nullptr};
static TaskHandle_t s_connectTask;

static bool onData(const uint8_t* data, size_t len, void*) {
    // USB host task: never block; if the LVGL task falls behind, bytes are
    // dropped and the line parser resynchronises at the next '\n'.
    xStreamBufferSend(s_rx, data, len, 0);
    return true;
}

static void onEvent(const cdc_acm_host_dev_event_data_t* ev, void*) {
    if (ev->type == CDC_ACM_HOST_DEVICE_DISCONNECTED) {
        ESP_LOGW(TAG, "controller disconnected");
        cdc_acm_dev_hdl_t h = s_dev.exchange(nullptr);
        if (h) cdc_acm_host_close(h);
        xTaskNotifyGive(s_connectTask);
    } else if (ev->type == CDC_ACM_HOST_ERROR) {
        ESP_LOGE(TAG, "CDC error %d", ev->data.error);
    }
}

static void hostTask(void*) {
    for (;;) {
        uint32_t flags = 0;
        usb_host_lib_handle_events(portMAX_DELAY, &flags);
        if (flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) usb_host_device_free_all();
    }
}

static void connectTask(void*) {
    cdc_acm_host_device_config_t cfg = {};
    cfg.connection_timeout_ms = 1000;
    cfg.out_buffer_size = 1024;
    cfg.in_buffer_size = 1024;
    cfg.event_cb = onEvent;
    cfg.data_cb = onData;
    for (;;) {
        if (!s_dev.load()) {
            cdc_acm_dev_hdl_t h = nullptr;
            if (cdc_acm_host_open(VID, PID, 0, &cfg, &h) == ESP_OK) {
                // The S3's USB Serial/JTAG needs no line coding; DTR tells it a host is reading.
                cdc_acm_host_set_control_line_state(h, true, false);
                xStreamBufferReset(s_rx);
                s_dev.store(h);
                ESP_LOGI(TAG, "controller connected");
            }
        }
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));   // retry every second, or at once after a disconnect
    }
}

void start() {
    s_rx = xStreamBufferCreate(16384, 1);
    usb_host_config_t host = {};
    host.skip_phy_setup = false;
    host.intr_flags = ESP_INTR_FLAG_LEVEL1;
    ESP_ERROR_CHECK(usb_host_install(&host));
    xTaskCreate(hostTask, "usb_host", 4096, nullptr, 10, nullptr);
    ESP_ERROR_CHECK(cdc_acm_host_install(nullptr));
    xTaskCreate(connectTask, "usb_connect", 4096, nullptr, 5, &s_connectTask);
}

bool connected() { return s_dev.load() != nullptr; }

void send(const std::string& line) {
    cdc_acm_dev_hdl_t h = s_dev.load();
    if (!h) return;
    if (cdc_acm_host_data_tx_blocking(h, (const uint8_t*)line.data(), line.size(), 50) != ESP_OK)
        ESP_LOGW(TAG, "send failed");
}

void poll(void (*fn)(const char*, size_t)) {
    static char line[LINE_CAP];
    static size_t len = 0;
    static bool overflow = false;
    uint8_t buf[512];
    size_t n;
    while ((n = xStreamBufferReceive(s_rx, buf, sizeof(buf), 0)) > 0) {
        for (size_t i = 0; i < n; ++i) {
            char c = (char)buf[i];
            if (c == '\r') continue;
            if (c == '\n') {
                if (!overflow && len) fn(line, len);
                len = 0;
                overflow = false;
            } else if (len < LINE_CAP - 1) {
                line[len++] = c;
            } else {
                overflow = true;
            }
        }
    }
}

} // namespace usblink
