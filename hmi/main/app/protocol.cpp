#include "protocol.h"

#include <ArduinoJson.h>
#include <stdio.h>
#include <string.h>

namespace protocol {

using namespace hmi;

static constexpr uint32_t LINK_TIMEOUT_MS = 1500;
static constexpr uint32_t WARN_MS = 15000;

// Same texts as the PC GUI (gui/ui/main_window.py).
static const char* tripText(const char* reason) {
    if (!strcmp(reason, "pick_timeout"))
        return "האקדח לא נפתח — הזרם בסליל לא עלה. בדוק שהאקדח מחובר ושהכבל תקין. "
               "אם האקדח לא בשימוש, הגדר את הסוג שלו ל'ללא'.";
    if (!strcmp(reason, "decay_timeout"))
        return "הזרם בסליל לא ירד אחרי סגירה. בדוק את האקדח והכבל.";
    if (!strcmp(reason, "close_late"))
        return "טיפה נסגרה באיחור ונסגרה בכוח. אם זה חוזר — פנה לטכנאי.";
    if (!strcmp(reason, "in1_stray"))
        return "יציאת האקדח נמצאה פתוחה בלי סיבה ונסגרה. אם זה חוזר — פנה לטכנאי.";
    if (!strcmp(reason, "tick_stalled"))
        return "מערכת הבטיחות של הבקר נעצרה והופעלה מחדש. אם זה חוזר — פנה לטכנאי.";
    return nullptr;
}

// Reasons the controller gives when it rejects set_config / set_pattern.
static const char* rejectText(const char* r) {
    static const struct { const char* key; const char* text; } map[] = {
        {"bad_pulses_per_mm", "פולסים למ\"מ חייב להיות גדול מ-0"},
        {"bad_pick_current", "זרם משיכה לא תקין"},
        {"pick_too_high", "זרם משיכה מעל 1.5A"},
        {"bad_hold_current", "זרם החזקה לא תקין"},
        {"hold_too_high", "זרם החזקה מעל 0.5A"},
        {"hold_ge_pick", "זרם ההחזקה חייב להיות קטן מזרם המשיכה"},
        {"bad_encoder_source", "מקור אנקודר לא תקין"},
        {"bad_paper_length", "אורך דף לא תקין"},
        {"too_many_elements", "יותר מ-64 מקטעים"},
        {"missing_start_end", "מקטע בלי התחלה או סוף"},
        {"end_before_start", "סוף מקטע לפני ההתחלה"},
        {"bad_spacing", "מרווח בין נקודות חייב להיות גדול מ-0"},
        {"bad_on_timeout", "גודל טיפה חייב להיות גדול מ-0"},
        {"bad_type", "סוג דפוס לא תקין"},
        {"save_failed", "שמירת התוכנית נכשלה (אולי אין מקום)"},
        {"rename_failed", "שינוי השם נכשל"},
        {"delete_failed", "המחיקה נכשלה"},
        {"load_failed", "טעינת התוכנית נכשלה"},
    };
    for (const auto& m : map) if (!strcmp(r, m.key)) return m.text;
    return nullptr;
}

static void showAlert(State& st, AlertLevel level, const std::string& text,
                      uint32_t now_ms, uint32_t timeout_ms) {
    // A stop message is only replaced by another stop message.
    if (st.alert.level == AlertLevel::Stop && level != AlertLevel::Stop) return;
    st.alert.level = level;
    st.alert.text = text;
    st.alert.until_ms = timeout_ms ? now_ms + timeout_ms : 0;
}

static void clearAlert(State& st, AlertLevel level) {
    if (st.alert.level == level) st.alert = Alert{};
}

static int gunOf(const char* cmd) {               // "gun3" -> 3, else 0
    if (strncmp(cmd, "gun", 3) == 0 && cmd[3] >= '1' && cmd[3] <= '4') return cmd[3] - '0';
    return 0;
}

static void onError(State& st, const char* cmd, const char* reason, uint32_t now) {
    if (!strcmp(cmd, "calib_arm") && !strcmp(reason, "no_pulses")) {
        showAlert(st, AlertLevel::Warn,
                  "קליברציה נכשלה — לא נספרו פולסים מהאנקודר בזמן שהדף עבר. "
                  "בדוק שהמסוע זז ושמקור האנקודר בהגדרות נכון. הקליברציה הקודמת לא השתנתה.",
                  now, WARN_MS);
        return;
    }
    int gun = gunOf(cmd);
    char where[32];
    if (gun) snprintf(where, sizeof(where), "אקדח %d", gun);
    else     snprintf(where, sizeof(where), "בקר");

    if (!strcmp(reason, "safety_stop")) {
        const char* cause = tripText(st.last_trip[gun].c_str());
        std::string t = std::string("המכונה נעצרה — ") + where + ": תקלות בטיחות חוזרות.\n";
        if (cause) t += std::string(cause) + "\n";
        t += "אחרי התיקון לחץ 'הפעל'.";
        showAlert(st, AlertLevel::Stop, t, now, 0);
        return;
    }
    if (const char* trip = tripText(reason)) {
        st.last_trip[gun] = reason;
        showAlert(st, AlertLevel::Warn, std::string(where) + ": " + trip, now, WARN_MS);
        return;
    }
    if (!strcmp(reason, "machine_active")) {
        showAlert(st, AlertLevel::Warn, "בדיקת אקדח אפשרית רק כשהמכונה עצורה.", now, 5000);
        return;
    }
    if (const char* t = rejectText(reason)) {
        showAlert(st, AlertLevel::Warn, std::string("הבקר דחה את השינוי: ") + t + " — הערך הקודם נשאר.", now, 8000);
        return;
    }
    if (!strcmp(reason, "no_pattern")) {
        showAlert(st, AlertLevel::Warn, "לאקדח הזה אין דפוס מוגדר.", now, 5000);
        return;
    }
    showAlert(st, AlertLevel::Warn, std::string("שגיאה: ") + cmd + " — " + reason, now, 5000);
}

static PatternType typeOf(const char* s) {
    if (!strcmp(s, "lines")) return PatternType::Lines;
    if (!strcmp(s, "dots"))  return PatternType::Dots;
    return PatternType::None;
}

bool handleLine(State& st, const char* line, size_t len, uint32_t now) {
    JsonDocument doc;
    if (deserializeJson(doc, line, len)) return false;
    const char* ev = doc["event"] | "";
    st.last_rx_ms = now;
    st.linked = true;

    if (!strcmp(ev, "status")) {
        bool wasCalib = st.calibrating;
        st.active      = doc["active"] | false;
        st.calibrating = doc["calibrating"] | false;
        st.fault       = doc["fault"] | false;
        st.eye         = doc["eye"] | false;
        st.speed_mm_s  = doc["speed_mm_s"] | 0.0f;
        st.pos_mm      = doc["pos_mm"] | 0.0f;
        st.sheet_count = doc["sheet_count"] | 0u;
        if (st.active) clearAlert(st, AlertLevel::Stop);     // stays until restarted
        if (st.calibrating && !wasCalib)
            showAlert(st, AlertLevel::Calib,
                      "מצב קליברציה — הדבק מושבת.\nהעבר דף אחד מול העין. הבקר סופר פולסים "
                      "מרגע שהעין עולה עד שהיא יורדת, ואז חוזר למצב הקודם.", now, 0);
        if (!st.calibrating) clearAlert(st, AlertLevel::Calib);
    } else if (!strcmp(ev, "config")) {
        Config& c = st.config;
        c.pulses_per_mm       = doc["pulses_per_mm"] | c.pulses_per_mm;
        c.min_speed_mm_s      = doc["min_speed_mm_s"] | c.min_speed_mm_s;
        c.photocell_offset_mm = doc["photocell_offset_mm"] | c.photocell_offset_mm;
        c.debounce_ms         = doc["debounce_ms"] | c.debounce_ms;
        c.pick_current_a      = doc["pick_current_a"] | c.pick_current_a;
        c.hold_current_a      = doc["hold_current_a"] | c.hold_current_a;
        c.encoder_source      = doc["encoder_source"] | c.encoder_source;
        c.photocell_invert    = doc["photocell_invert"] | c.photocell_invert;
        c.calib_paper_mm      = doc["calib_paper_mm"] | c.calib_paper_mm;
    } else if (!strcmp(ev, "pattern")) {
        int gun = doc["gun"] | 0;
        if (gun >= 1 && gun <= NUM_GUNS) {
            GunPattern& p = st.pattern[gun - 1];
            p.type = typeOf(doc["type"] | "none");
            p.on_timeout_ms = doc["on_timeout_ms"] | p.on_timeout_ms;
            p.elements.clear();
            for (JsonObjectConst e : doc["elements"].as<JsonArrayConst>()) {
                if ((int)p.elements.size() >= MAX_ELEMENTS) break;
                PatternElement pe;
                pe.start_mm   = e["start"] | 0.0f;
                pe.end_mm     = e["end"] | 0.0f;
                pe.spacing_mm = e["spacing"] | 0.0f;
                p.elements.push_back(pe);
            }
        }
    } else if (!strcmp(ev, "programs_list")) {
        st.programs.clear();
        for (JsonObjectConst o : doc["programs"].as<JsonArrayConst>()) {
            Program p;
            p.id = o["id"] | 0;
            p.name = o["name"] | "";
            st.programs.push_back(p);
        }
        st.active_program = doc["active_id"] | -1;
    } else if (!strcmp(ev, "error")) {
        onError(st, doc["cmd"] | "", doc["reason"] | "", now);
    } else if (!strcmp(ev, "calib_result")) {
        char t[200];
        snprintf(t, sizeof(t), "קליברציה הושלמה: %.4f pulses/mm — נשמר. "
                 "המכונה חזרה למצב שהייתה בו לפני הקליברציה.", (double)(doc["pulses_per_mm"] | 0.0f));
        showAlert(st, AlertLevel::Info, t, now, WARN_MS);
    } else if (!strcmp(ev, "watchdog_timeout")) {
        showAlert(st, AlertLevel::Stop, "המכונה נעצרה — אבד הקשר עם המסך.\nלחץ 'הפעל' כדי להמשיך.", now, 0);
    }
    // "ack", "ready", "debug": nothing to show
    st.revision++;
    return true;
}

void tick(State& st, uint32_t now) {
    bool changed = false;
    if (st.linked && now - st.last_rx_ms > LINK_TIMEOUT_MS) { st.linked = false; changed = true; }
    if (st.alert.level != AlertLevel::None && st.alert.until_ms && (int32_t)(now - st.alert.until_ms) >= 0) {
        st.alert = Alert{}; changed = true;
    }
    if (st.admin && (int32_t)(now - st.admin_until_ms) >= 0) { st.admin = false; changed = true; }
    if (changed) st.revision++;
}

static std::string line(JsonDocument& doc) {
    std::string s;
    serializeJson(doc, s);
    s += '\n';
    return s;
}

std::string cmdPing()            { JsonDocument d; d["cmd"] = "ping"; return line(d); }
std::string cmdGetState()        { JsonDocument d; d["cmd"] = "get_state"; return line(d); }
std::string cmdResetSheetCount() { JsonDocument d; d["cmd"] = "reset_sheet_count"; return line(d); }
std::string cmdCalibCancel()     { JsonDocument d; d["cmd"] = "calib_cancel"; return line(d); }
std::string cmdSetActive(bool a) { JsonDocument d; d["cmd"] = "set_active"; d["active"] = a; return line(d); }
std::string cmdTestOpen(int gun, uint32_t ms) {
    JsonDocument d; d["cmd"] = "test_open"; d["gun"] = gun; d["timeout_ms"] = ms; return line(d);
}
std::string cmdTestClose(int gun) { JsonDocument d; d["cmd"] = "test_close"; d["gun"] = gun; return line(d); }
std::string cmdLoadProgram(int id) { JsonDocument d; d["cmd"] = "load_program"; d["id"] = id; return line(d); }
std::string cmdCalibArm(float mm) { JsonDocument d; d["cmd"] = "calib_arm"; d["paper_length_mm"] = mm; return line(d); }

std::string cmdSetConfig(const char* key, float v) {
    JsonDocument d; d["cmd"] = "set_config"; d[key] = v; return line(d);
}
std::string cmdSetConfigInt(const char* key, int v) {
    JsonDocument d; d["cmd"] = "set_config"; d[key] = v; return line(d);
}
std::string cmdSetConfigBool(const char* key, bool v) {
    JsonDocument d; d["cmd"] = "set_config"; d[key] = v; return line(d);
}

std::string cmdSetPattern(int gun, const GunPattern& p) {
    JsonDocument d;
    d["cmd"] = "set_pattern";
    d["gun"] = gun;
    d["type"] = p.type == PatternType::Lines ? "lines" : p.type == PatternType::Dots ? "dots" : "none";
    d["on_timeout_ms"] = p.on_timeout_ms;
    JsonArray arr = d["elements"].to<JsonArray>();
    if (p.type != PatternType::None) {
        for (const auto& e : p.elements) {
            JsonObject o = arr.add<JsonObject>();
            o["start"] = e.start_mm;
            o["end"] = e.end_mm;
            if (p.type == PatternType::Dots) o["spacing"] = e.spacing_mm;
        }
    }
    return line(d);
}

std::string cmdSaveProgram(int id, const std::string& name) {
    JsonDocument d; d["cmd"] = "save_program"; d["id"] = id; d["name"] = name; return line(d);
}
std::string cmdRenameProgram(int id, const std::string& name) {
    JsonDocument d; d["cmd"] = "rename_program"; d["id"] = id; d["name"] = name; return line(d);
}
std::string cmdDeleteProgram(int id) { JsonDocument d; d["cmd"] = "delete_program"; d["id"] = id; return line(d); }

bool validatePattern(const GunPattern& p, std::string& why) {
    char b[160];
    if (p.on_timeout_ms <= 0) { why = "גודל טיפה חייב להיות גדול מ-0"; return false; }
    if (p.type == PatternType::None) return true;
    if ((int)p.elements.size() > MAX_ELEMENTS) { why = "יותר מ-64 מקטעים"; return false; }
    for (size_t i = 0; i < p.elements.size(); ++i) {
        const auto& e = p.elements[i];
        if (e.start_mm < 0) { snprintf(b, sizeof(b), "מקטע %u: התחלה לפני 0", (unsigned)(i + 1)); why = b; return false; }
        if (e.end_mm < e.start_mm) { snprintf(b, sizeof(b), "מקטע %u: הסוף לפני ההתחלה", (unsigned)(i + 1)); why = b; return false; }
        if (p.type == PatternType::Dots && e.spacing_mm <= 0) {
            snprintf(b, sizeof(b), "מקטע %u: מרווח חייב להיות גדול מ-0", (unsigned)(i + 1)); why = b; return false;
        }
        if (i > 0 && e.start_mm < p.elements[i - 1].end_mm) {
            snprintf(b, sizeof(b), "מקטע %u חופף למקטע %u", (unsigned)(i + 1), (unsigned)i); why = b; return false;
        }
    }
    return true;
}

} // namespace protocol
