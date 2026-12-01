#pragma once

// =============================================================================
// NDJSON command links.  One Core-0 RX task per serial link:
//   uart_rx  UART0 via the CP2102  -- the PC GUI           (always)
//   usb_rx   native USB CDC         -- the touch screen     (HMI_USB_LINK=1)
// Each task reads bytes non-blocking, accumulates a line until '\n', parses
// with ArduinoJson v7, dispatches through cmd::dispatch and answers ack /
// error on the link the command came from.
// Every accepted command refreshes cfg::g_sys.lastCmdMs (watchdog feed), so
// either link keeps the machine alive.
// =============================================================================

namespace uartjson {

void init();  // call after evt::init()

} // namespace uartjson
