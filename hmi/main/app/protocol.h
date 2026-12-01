#pragma once
// =============================================================================
// NDJSON protocol between the touch screen and the controller.  Same protocol
// as the PC GUI (gui/app/protocol.py) and the controller (src/comms/*).
//
//   handleLine()  one received line  -> updates hmi::State
//   cmd*()        builds one command line (with the trailing '\n')
// =============================================================================
#include <string>
#include "hmi_state.h"

namespace protocol {

// Parse one event line from the controller and apply it to `st`.
// `now_ms` is the screen's clock (for alert time-outs and link supervision).
// Returns false if the line was not valid JSON.
bool handleLine(hmi::State& st, const char* line, size_t len, uint32_t now_ms);

// Call periodically: drops the link after 1.5 s without data, expires alerts
// and admin mode.
void tick(hmi::State& st, uint32_t now_ms);

std::string cmdPing();
std::string cmdGetState();
std::string cmdSetActive(bool active);
std::string cmdTestOpen(int gun_1based, uint32_t timeout_ms);
std::string cmdTestClose(int gun_1based);
std::string cmdResetSheetCount();
std::string cmdLoadProgram(int id);
std::string cmdCalibArm(float paper_length_mm);
std::string cmdCalibCancel();

} // namespace protocol
