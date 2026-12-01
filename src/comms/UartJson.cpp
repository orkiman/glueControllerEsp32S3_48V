#include "UartJson.h"
#include "CommandDispatcher.h"
#include "Events.h"
#include "hw/Pins.h"

#include <Arduino.h>

namespace uartjson {

static constexpr size_t LINE_CAP = 4096;   // fits a full 64-element pattern

struct Link {
    Stream*          port;
    livesync::Source src;
    uint8_t          mask;     // evt::LINK_*
    char             line[LINE_CAP];
    size_t           len;
    bool             overflow;
};

static Link s_uart{&Serial, livesync::Source::Uart, evt::LINK_UART, {}, 0, false};
#if HMI_USB_LINK
static Link s_usb{&USBSerial, livesync::Source::Usb, evt::LINK_USB, {}, 0, false};
#endif

// -------- RX task (one per link) ---------------------------------------------

static void rxTask(void* arg) {
    Link& k = *static_cast<Link*>(arg);

    for (;;) {
        while (k.port->available() > 0) {
            int c = k.port->read();
            if (c < 0) break;

            if (c == '\r') continue;
            if (c == '\n') {
                if (k.overflow) {
                    evt::postError("", "line_too_long", k.mask);
                } else if (k.len > 0) {
                    k.line[k.len] = '\0';
                    cmd::Result res = cmd::dispatch(k.line, k.len, k.src);
                    if (res.ok) {
                        evt::postAck(res.cmd, k.mask);
                    } else {
                        evt::postError(res.cmd, res.reason, k.mask);
                    }
                }
                k.len = 0;
                k.overflow = false;
                continue;
            }
            if (k.len < LINE_CAP - 1) k.line[k.len++] = (char)c;
            else                      k.overflow = true;
        }
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

void init() {
    Serial.begin(115200, SERIAL_8N1, pins::UART_RX, pins::UART_TX);
    Serial.setRxBufferSize(2048);
    xTaskCreatePinnedToCore(rxTask, "uart_rx", 8192, &s_uart, 4, nullptr, 0);

#if HMI_USB_LINK
    // Native USB (USB Serial/JTAG controller): a CDC device for the touch
    // screen, which is the USB host.  Plugging / unplugging is handled by the
    // core; the emitter never blocks on it (see evt::emitterTask).
    USBSerial.setRxBufferSize(2048);
    USBSerial.setTxBufferSize(8192);     // a full pattern line fits whole
    USBSerial.setTxTimeoutMs(0);
    USBSerial.begin();
    xTaskCreatePinnedToCore(rxTask, "usb_rx", 8192, &s_usb, 4, nullptr, 0);
#endif
}

} // namespace uartjson
