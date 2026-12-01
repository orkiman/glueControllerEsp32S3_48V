#pragma once
// =============================================================================
// Link to the controller over USB: the screen is the USB host (OTG port), the
// controller's ESP32-S3 DevKit is a CDC-ACM device on its native USB port
// (USB Serial/JTAG, VID 0x303A PID 0x1001).  Reconnects by itself.
//
//   received bytes  -> stream buffer -> lines, handed out by poll() in the LVGL task
//   send()          -> blocking write with a short timeout, dropped when unplugged
// =============================================================================
#include <stddef.h>
#include <string>

namespace usblink {

void start();                          // installs the USB host and starts the connect task

// LVGL task only: hands every complete received line to `fn`.
void poll(void (*fn)(const char* line, size_t len));

void send(const std::string& line);   // any task; no-op while not connected
bool connected();

} // namespace usblink
