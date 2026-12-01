// =============================================================================
// HMI simulator: runs the real UI code (hmi/main/ui, hmi/main/app) on a PC
// with a headless 1024 x 600 display, feeds it scripted controller messages
// and writes a screenshot of each scene to out/<name>.ppm.
// =============================================================================
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <string>
#include <vector>

#include "lvgl.h"
#include "app/app.h"
#include "ui/ui.h"

static constexpr int W = 1024, H = 600;
static uint16_t s_fb[W * H];
static uint32_t s_now = 1000;
static std::vector<std::string> s_sent;

static void flush(lv_display_t* d, const lv_area_t* a, uint8_t* px) {
    const uint16_t* src = (const uint16_t*)px;
    for (int y = a->y1; y <= a->y2; ++y)
        for (int x = a->x1; x <= a->x2; ++x) s_fb[y * W + x] = *src++;
    lv_display_flush_ready(d);
}

static uint32_t tick() { return s_now; }
static void send(const std::string& l) { s_sent.push_back(l); }

static void feed(const char* json) { app::onLine(json, strlen(json)); }

static void run(uint32_t ms) {          // advance time and let LVGL work
    for (uint32_t t = 0; t < ms; t += 10) { s_now += 10; lv_timer_handler(); }
}

static void shot(const char* name) {
    run(200);
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(nullptr);
    std::string path = std::string("out/") + name + ".ppm";
    FILE* f = fopen(path.c_str(), "wb");
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int i = 0; i < W * H; ++i) {
        uint16_t c = s_fb[i];
        uint8_t rgb[3] = {(uint8_t)(((c >> 11) & 0x1f) * 255 / 31), (uint8_t)(((c >> 5) & 0x3f) * 255 / 63),
                          (uint8_t)((c & 0x1f) * 255 / 31)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("shot %s\n", name);
}

static void status(bool active, float speed, unsigned sheets, bool eye, bool calib = false) {
    char b[256];
    snprintf(b, sizeof(b), "{\"event\":\"status\",\"pos_mm\":120,\"speed_mm_s\":%.1f,\"active\":%s,"
             "\"calibrating\":%s,\"eye\":%s,\"in1_24v\":%s,\"sheet_count\":%u,\"rt_ticks\":1}",
             speed, active ? "true" : "false", calib ? "true" : "false", eye ? "true" : "false",
             eye ? "true" : "false", sheets);
    feed(b);
}

int main() {
    lv_init();
    lv_tick_set_cb(tick);
    lv_display_t* disp = lv_display_create(W, H);
    static uint16_t buf[W * H];
    lv_display_set_buffers(disp, buf, nullptr, sizeof(buf), LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(disp, flush);

    app::init(send, tick);
    ui::create();
    shot("00_no_link");

    // controller connects: full state
    feed("{\"event\":\"programs_list\",\"active_id\":2,\"programs\":[{\"id\":1,\"name\":\"קופסה 20x30\"},"
         "{\"id\":2,\"name\":\"מעטפה A4 — פס כפול\"},{\"id\":3,\"name\":\"כרטיס ברכה\"},{\"id\":4,\"name\":\"שקית נייר\"}]}");
    feed("{\"event\":\"config\",\"pulses_per_mm\":1.9874,\"min_speed_mm_s\":50,\"photocell_offset_mm\":12.5,"
         "\"debounce_ms\":5,\"pick_current_a\":1.2,\"hold_current_a\":0.4,\"encoder_source\":0,"
         "\"photocell_invert\":false,\"calib_paper_mm\":297}");
    feed("{\"event\":\"pattern\",\"gun\":1,\"type\":\"lines\",\"on_timeout_ms\":1.2,\"elements\":[{\"start\":20,\"end\":120},{\"start\":180,\"end\":280}]}");
    feed("{\"event\":\"pattern\",\"gun\":2,\"type\":\"dots\",\"on_timeout_ms\":1.8,\"elements\":[{\"start\":30,\"end\":270,\"spacing\":8}]}");
    feed("{\"event\":\"pattern\",\"gun\":3,\"type\":\"lines\",\"on_timeout_ms\":1.2,\"elements\":[{\"start\":60,\"end\":240}]}");
    feed("{\"event\":\"pattern\",\"gun\":4,\"type\":\"none\",\"on_timeout_ms\":1.2,\"elements\":[]}");
    status(true, 1417, 12834, true);
    shot("01_work_running");

    status(false, 0, 12834, false);
    shot("02_work_stopped");

    ui::showTab(ui::TAB_TESTS);
    shot("03_tests");
    ui::showTab(ui::TAB_PROGRAMS);
    shot("04_programs");
    ui::showTab(ui::TAB_PATTERNS);
    shot("05_patterns");
    ui::showTab(ui::TAB_SETTINGS);
    shot("06_settings");

    ui::showTab(ui::TAB_WORK);
    feed("{\"event\":\"error\",\"cmd\":\"gun3\",\"reason\":\"pick_timeout\"}");
    status(true, 1250, 12840, false);
    shot("07_warning");
    feed("{\"event\":\"error\",\"cmd\":\"gun3\",\"reason\":\"safety_stop\"}");
    status(false, 0, 12840, false);
    shot("08_safety_stop");

    ui::openAdminPrompt();
    shot("09_admin_prompt");
    ui::closeModal();

    printf("commands sent by the screen (first 6 of %zu):\n", s_sent.size());
    for (size_t i = 0; i < s_sent.size() && i < 6; ++i) printf("  %s", s_sent[i].c_str());
    return 0;
}
