#pragma once
// =============================================================================
// Glue between the link to the controller and the UI.  Platform independent:
// the platform passes in a send function and a millisecond clock, feeds every
// received line to onLine() and calls tick() every ~50 ms, all from the
// LVGL task (LVGL and hmi::State are not thread safe).
// =============================================================================
#include <stddef.h>
#include <stdint.h>
#include <string>
#include "hmi_state.h"

namespace app {

using SendFn = void (*)(const std::string& line);
using NowFn  = uint32_t (*)();

void init(SendFn send, NowFn now);
void onLine(const char* line, size_t len);
void tick();                       // pings every 500 ms, asks for the full state on (re)connect

hmi::State& state();
uint32_t now();
void send(const std::string& line);

// Admin mode (screen only; same rule as the PC GUI: password 1234, 10 min).
bool tryAdmin(const char* password);
void leaveAdmin();

} // namespace app
