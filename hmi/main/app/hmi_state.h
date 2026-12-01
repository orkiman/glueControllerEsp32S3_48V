#pragma once
// =============================================================================
// Touch-screen HMI: everything the screen knows about the controller.
//
// Filled by protocol::handleLine() from the controller's NDJSON events; read
// by the UI.  Plain data, no LVGL, no platform code, so the same file builds
// on the ESP32-P4 and in the PC simulator.
// =============================================================================
#include <stdint.h>
#include <string>
#include <vector>

namespace hmi {

constexpr int NUM_GUNS = 4;
constexpr int MAX_ELEMENTS = 64;
constexpr size_t MAX_PROGRAMS = 20;        // controller's program store

enum class PatternType : uint8_t { None, Lines, Dots };

struct PatternElement {
    float start_mm = 0, end_mm = 0, spacing_mm = 0;
};

struct GunPattern {
    PatternType type = PatternType::None;
    float on_timeout_ms = 1.2f;
    std::vector<PatternElement> elements;
};

struct Config {
    float pulses_per_mm = 1.0f;
    float min_speed_mm_s = 0;
    float photocell_offset_mm = 0;
    float debounce_ms = 0;
    float pick_current_a = 1.0f;
    float hold_current_a = 0.3f;
    int   encoder_source = 0;      // 0 = fast 5 V input, 1 = 24 V input 4
    bool  photocell_invert = false;
    float calib_paper_mm = 0;
};

struct Program {
    int id = 0;
    std::string name;
};

enum class AlertLevel : uint8_t { None, Info, Warn, Stop, Calib };

struct Alert {
    AlertLevel level = AlertLevel::None;
    std::string text;
    uint32_t until_ms = 0;         // 0 = until cleared
};

struct State {
    // link
    bool     linked = false;       // a status event arrived recently
    uint32_t last_rx_ms = 0;

    // live status (5 Hz "status" event)
    bool     active = false;
    bool     calibrating = false;
    bool     fault = false;
    bool     eye = false;          // eye sees a sheet
    float    speed_mm_s = 0;
    float    pos_mm = 0;
    uint32_t sheet_count = 0;

    // configuration, patterns, programs (config / pattern / programs_list)
    Config     config;
    GunPattern pattern[NUM_GUNS];
    std::vector<Program> programs;
    int        active_program = -1;

    // operator messages
    Alert    alert;
    std::string last_trip[NUM_GUNS + 1];   // per gun (index 1..4), 0 = controller

    // local (screen only)
    bool     admin = false;
    uint32_t admin_until_ms = 0;
    uint32_t test_duration_ms = 2000;

    uint32_t revision = 0;         // bumped on every change; the UI redraws when it moves

    const char* programName() const {
        for (const auto& p : programs)
            if (p.id == active_program) return p.name.c_str();
        return "";
    }
};

} // namespace hmi
