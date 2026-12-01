#include "LiveSync.h"
#include "Events.h"
#include "config/Config.h"
#include "hw/Pins.h"
#include "rt/Control.h"
#include "storage/ProgramStore.h"

#include <atomic>
#include <cstring>
#include <freertos/semphr.h>

namespace livesync {

static SemaphoreHandle_t     s_mtx = nullptr;
static std::atomic<uint32_t> s_rev{1};

static std::atomic<uint32_t> s_calibBits{0};
static std::atomic<bool>     s_calibPending{false};

void init() {
    if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
}

void lock() {
    if (s_mtx) xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY);
}

void unlock() {
    if (s_mtx) xSemaphoreGiveRecursive(s_mtx);
}

uint32_t revision() {
    return s_rev.load(std::memory_order_acquire);
}

static inline void bump() {
    s_rev.fetch_add(1, std::memory_order_acq_rel);
}

uint8_t linkOf(Source src) {
    switch (src) {
        case Source::Uart: return evt::LINK_UART;
        case Source::Usb:  return evt::LINK_USB;
        default:           return 0;
    }
}

uint8_t othersOf(Source src) {
    return evt::LINKS_PRESENT & static_cast<uint8_t>(~linkOf(src));
}

void configChanged(Source src) {
    bump();
    uint8_t dest = othersOf(src);
    if (dest) evt::postConfig(cfg::Config::active(), dest);
}

void patternChanged(uint8_t gun_1based, Source src) {
    bump();
    uint8_t dest = othersOf(src);
    if (dest && gun_1based >= 1 && gun_1based <= pins::NUM_GUNS) {
        evt::postPattern(gun_1based, &cfg::Config::active()->pattern[gun_1based - 1], dest);
    }
}

void emitProgramsList(uint8_t dest) {
    prog::ProgramMeta list[prog::MAX_PROGRAMS];
    size_t count = 0;
    if (prog::list(list, prog::MAX_PROGRAMS, count)) {
        evt::postProgramsList(list, count, prog::activeId(), dest);
    }
}

void programsChanged() {
    bump();
    emitProgramsList();
}

void emitFullState(uint8_t dest) {
    const cfg::RuntimeConfig* c = cfg::Config::active();
    evt::postConfig(c, dest);
    for (uint8_t g = 0; g < pins::NUM_GUNS; ++g) {
        evt::postPattern(g + 1, &c->pattern[g], dest);
    }
    emitProgramsList(dest);
}

void programLoaded() {
    bump();
    emitFullState();
}

void IRAM_ATTR postCalibration(float pulses_per_mm) {
    uint32_t bits;
    std::memcpy(&bits, &pulses_per_mm, sizeof(bits));
    s_calibBits.store(bits, std::memory_order_release);
    s_calibPending.store(true, std::memory_order_release);
}

void service() {
    if (!s_calibPending.exchange(false, std::memory_order_acq_rel)) return;
    uint32_t bits = s_calibBits.load(std::memory_order_acquire);
    float ppm;
    std::memcpy(&ppm, &bits, sizeof(ppm));

    Guard g;
    // Cancelled (calib_cancel / set_active) after the sheet passed: drop it.
    if (!cfg::g_sys.calibrating.load(std::memory_order_acquire)) return;
    if (ppm > 0.0f) {
        cfg::RuntimeConfig* s = cfg::Config::editScratch();
        s->pulses_per_mm = ppm;
        cfg::Config::publish();
        rt::onConfigApplied();
        prog::markDirty();
        configChanged(Source::Internal);
        evt::postCalibResult(ppm);
    } else {
        evt::postError("calib_arm", "no_pulses");
    }
    rt::onCalibDone(ppm);     // leave calibration mode, restore active state
}

} // namespace livesync
