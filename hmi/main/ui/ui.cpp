#include "ui.h"

#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include "lvgl.h"
#include "app/app.h"
#include "app/protocol.h"

LV_FONT_DECLARE(font_he_20);
LV_FONT_DECLARE(font_he_26);
LV_FONT_DECLARE(font_he_bold_26);
LV_FONT_DECLARE(font_he_bold_34);
LV_FONT_DECLARE(font_he_bold_56);
LV_FONT_DECLARE(font_he_bold_84);

namespace ui {

// ----------------------------------------------------------------------------- look
namespace col {
static lv_color_t bg()      { return lv_color_hex(0x15191e); }
static lv_color_t panel()   { return lv_color_hex(0x232930); }
static lv_color_t panel2()  { return lv_color_hex(0x2d343c); }
static lv_color_t text()    { return lv_color_hex(0xeceff2); }
static lv_color_t muted()   { return lv_color_hex(0x9aa4ae); }
static lv_color_t accent()  { return lv_color_hex(0x2f7de1); }
static lv_color_t green()   { return lv_color_hex(0x23944a); }
static lv_color_t red()     { return lv_color_hex(0xc0392b); }
static lv_color_t amber()   { return lv_color_hex(0xd99a1b); }
static lv_color_t grey()    { return lv_color_hex(0x4a525c); }
static lv_color_t lines()   { return lv_color_hex(0x3d8ee8); }
static lv_color_t dots()    { return lv_color_hex(0x1fa89a); }
static lv_color_t eyeOn()   { return lv_color_hex(0xf2c230); }
}

static constexpr int W = 1024, H = 600;
static constexpr int HEADER_H = 76, NAV_H = 84;
static constexpr int BODY_H = H - HEADER_H - NAV_H;
static constexpr int GAP = 14;

// ----------------------------------------------------------------------------- widgets we update
static struct {
    lv_obj_t* header;
    lv_obj_t* connDot;
    lv_obj_t* connText;
    lv_obj_t* programText;
    lv_obj_t* statePill;
    lv_obj_t* stateText;
    lv_obj_t* adminBtn;
    lv_obj_t* adminText;

    lv_obj_t* alert;
    lv_obj_t* alertText;

    lv_obj_t* tabs[TAB_COUNT];
    lv_obj_t* navBtn[TAB_COUNT];
    Tab current;

    // work
    lv_obj_t* runBtn;
    lv_obj_t* runText;
    lv_obj_t* runHint;
    lv_obj_t* speedValue;
    lv_obj_t* speedSub;
    lv_obj_t* sheetsValue;
    lv_obj_t* sheetsReset;
    lv_obj_t* eyeDot;
    lv_obj_t* eyeText;
    lv_obj_t* gunBox[hmi::NUM_GUNS];
    lv_obj_t* gunType[hmi::NUM_GUNS];

    // tests
    lv_obj_t* testBtn[hmi::NUM_GUNS];
    lv_obj_t* testSub[hmi::NUM_GUNS];
    lv_obj_t* testNote;

    // programs
    lv_obj_t* progList;
    lv_obj_t* progCurrent;
    lv_obj_t* progBtn[4];

    // patterns
    lv_obj_t* patOverview;
    lv_obj_t* patEditor;
    lv_obj_t* edMsg;
    lv_obj_t* lane[hmi::NUM_GUNS];
    lv_obj_t* laneTitle[hmi::NUM_GUNS];
    lv_obj_t* patScale;

    // settings
    lv_obj_t* setValue[10];
    lv_obj_t* calibBtn;
    lv_obj_t* calibText;
    lv_obj_t* setNote;

    lv_obj_t* modal;
    lv_obj_t* modalTa;
    lv_obj_t* modalMsg;
} w;

static uint32_t s_rev = 0xffffffff;
static std::string s_progSig, s_patSig;   // rebuild lists only when their content changes

// ----------------------------------------------------------------------------- helpers
// Note: in LVGL 9.1 a right-to-left flex row with free space is shifted by
// that free space (CENTER / SPACE_* main alignment).  Rows that must be
// centred are therefore sized to their content (LV_SIZE_CONTENT) and the row
// itself is centred in its parent.
static lv_obj_t* box(lv_obj_t* parent, int width, int height, lv_color_t bg, int radius = 12) {
    lv_obj_t* o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, width, height);
    lv_obj_set_style_bg_color(o, bg, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static lv_obj_t* label(lv_obj_t* parent, const lv_font_t* font, lv_color_t color, const char* text) {
    lv_obj_t* l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, color, 0);
    lv_label_set_text(l, text);
    return l;
}

static lv_obj_t* button(lv_obj_t* parent, int width, int height, lv_color_t bg, const char* text,
                        const lv_font_t* font, lv_event_cb_t cb, void* user, lv_obj_t** labelOut = nullptr) {
    lv_obj_t* b = lv_button_create(parent);
    lv_obj_set_size(b, width, height);
    lv_obj_set_style_bg_color(b, bg, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(b, 14, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_bg_color(b, col::grey(), LV_STATE_DISABLED);
    lv_obj_set_style_text_color(b, col::muted(), LV_STATE_DISABLED);
    lv_obj_t* l = label(b, font, col::text(), text);
    lv_obj_center(l);
    if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
    if (labelOut) *labelOut = l;
    return b;
}

static void setEnabled(lv_obj_t* o, bool on) {
    if (on) lv_obj_remove_state(o, LV_STATE_DISABLED);
    else    lv_obj_add_state(o, LV_STATE_DISABLED);
}

static void setHidden(lv_obj_t* o, bool hidden) {
    if (hidden) lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
    else        lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void rowFlex(lv_obj_t* o, lv_flex_align_t main, int gap) {
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(o, main, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(o, gap, 0);
}

static void colFlex(lv_obj_t* o, lv_flex_align_t main, int gap) {
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(o, main, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(o, gap, 0);
}

static const char* typeName(hmi::PatternType t) {
    switch (t) {
        case hmi::PatternType::Lines: return "קווים";
        case hmi::PatternType::Dots:  return "נקודות";
        default:                      return "ללא";
    }
}

static lv_color_t typeColor(hmi::PatternType t) {
    switch (t) {
        case hmi::PatternType::Lines: return col::lines();
        case hmi::PatternType::Dots:  return col::dots();
        default:                      return col::grey();
    }
}

// ----------------------------------------------------------------------------- modal dialogs
using ConfirmFn = void (*)(void* user);
static ConfirmFn s_confirmFn = nullptr;
static void* s_confirmUser = nullptr;

void closeModal() {
    // async: closeModal is often called from an event of a widget inside the modal
    if (w.modal) lv_obj_delete_async(w.modal);
    w.modal = nullptr;
    w.modalTa = nullptr;
    w.modalMsg = nullptr;
}

static void onModalCancel(lv_event_t*) { closeModal(); }

static void onModalOk(lv_event_t*) {
    ConfirmFn fn = s_confirmFn;
    void* user = s_confirmUser;
    closeModal();
    if (fn) fn(user);
}

static lv_obj_t* modalFrame(int width, int height) {
    closeModal();
    w.modal = box(lv_layer_top(), W, H, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(w.modal, LV_OPA_60, 0);
    lv_obj_add_flag(w.modal, LV_OBJ_FLAG_CLICKABLE);       // swallow touches behind
    lv_obj_t* card = box(w.modal, width, height, col::panel2(), 16);
    lv_obj_set_style_base_dir(card, LV_BASE_DIR_RTL, 0);
    lv_obj_set_style_pad_all(card, 20, 0);
    lv_obj_center(card);
    return card;
}

static void confirm(const char* question, const char* okText, lv_color_t okColor, ConfirmFn fn, void* user) {
    lv_obj_t* card = modalFrame(600, 270);
    colFlex(card, LV_FLEX_ALIGN_SPACE_BETWEEN, 10);
    lv_obj_t* q = label(card, &font_he_bold_26, col::text(), question);
    lv_label_set_long_mode(q, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(q, lv_pct(100));
    lv_obj_set_style_text_align(q, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_t* row = box(card, LV_SIZE_CONTENT, 90, col::panel2(), 0);
    rowFlex(row, LV_FLEX_ALIGN_CENTER, 30);
    s_confirmFn = fn;
    s_confirmUser = user;
    button(row, 230, 80, okColor, okText, &font_he_bold_26, onModalOk, nullptr);
    if (fn) button(row, 230, 80, col::grey(), "ביטול", &font_he_bold_26, onModalCancel, nullptr);
}

static void onAdminKey(lv_event_t* e) {
    lv_obj_t* kb = (lv_obj_t*)lv_event_get_target(e);
    uint32_t id = lv_buttonmatrix_get_selected_button(kb);
    const char* txt = lv_buttonmatrix_get_button_text(kb, id);
    if (!txt) return;
    if (!strcmp(txt, "אישור")) {
        if (app::tryAdmin(lv_textarea_get_text(w.modalTa))) {
            closeModal();
            refresh();
        } else {
            lv_textarea_set_text(w.modalTa, "");
            lv_label_set_text(w.modalMsg, "סיסמה שגויה");
            lv_obj_set_style_text_color(w.modalMsg, col::red(), 0);
        }
    } else if (!strcmp(txt, "ביטול")) {
        closeModal();
    } else if (!strcmp(txt, LV_SYMBOL_BACKSPACE)) {
        lv_textarea_delete_char(w.modalTa);
    } else {
        lv_textarea_add_text(w.modalTa, txt);
    }
}

void openAdminPrompt() {
    static const char* keys[] = {"1", "2", "3", "\n", "4", "5", "6", "\n", "7", "8", "9", "\n",
                                 LV_SYMBOL_BACKSPACE, "0", "אישור", "\n", "ביטול", ""};
    lv_obj_t* card = modalFrame(460, 560);
    colFlex(card, LV_FLEX_ALIGN_START, 10);
    label(card, &font_he_bold_26, col::text(), "כניסה למצב מנהל");
    w.modalMsg = label(card, &font_he_20, col::muted(), "הקש סיסמה (1234)");
    w.modalTa = lv_textarea_create(card);
    lv_textarea_set_one_line(w.modalTa, true);
    lv_textarea_set_password_mode(w.modalTa, true);
    lv_textarea_set_max_length(w.modalTa, 8);
    lv_obj_set_width(w.modalTa, 260);
    lv_obj_set_style_text_font(w.modalTa, &font_he_bold_34, 0);
    lv_obj_set_style_text_align(w.modalTa, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_t* kb = lv_buttonmatrix_create(card);
    lv_buttonmatrix_set_map(kb, keys);
    lv_obj_set_size(kb, 400, 340);
    lv_obj_set_style_text_font(kb, &font_he_bold_26, 0);
    lv_obj_set_style_bg_opa(kb, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(kb, 0, 0);
    lv_obj_set_style_bg_color(kb, col::panel(), LV_PART_ITEMS);
    lv_obj_set_style_text_color(kb, col::text(), LV_PART_ITEMS);
    lv_obj_add_event_cb(kb, onAdminKey, LV_EVENT_VALUE_CHANGED, nullptr);
}

// ----------------------------------------------------------------------------- header
static void onAdmin(lv_event_t*) {
    if (app::state().admin) { app::leaveAdmin(); refresh(); }
    else openAdminPrompt();
}

static void buildHeader(lv_obj_t* scr) {
    w.header = box(scr, W, HEADER_H, col::panel(), 0);
    lv_obj_set_style_pad_hor(w.header, 18, 0);
    rowFlex(w.header, LV_FLEX_ALIGN_START, 18);

    lv_obj_t* conn = box(w.header, LV_SIZE_CONTENT, 50, col::panel(), 0);
    rowFlex(conn, LV_FLEX_ALIGN_START, 10);
    w.connDot = box(conn, 18, 18, col::grey(), LV_RADIUS_CIRCLE);
    w.connText = label(conn, &font_he_20, col::muted(), "אין קשר");

    w.programText = label(w.header, &font_he_bold_26, col::text(), "");
    lv_obj_set_flex_grow(w.programText, 1);
    lv_label_set_long_mode(w.programText, LV_LABEL_LONG_DOT);

    w.statePill = box(w.header, 210, 50, col::grey(), 25);
    w.stateText = label(w.statePill, &font_he_bold_26, col::text(), "");
    lv_obj_center(w.stateText);

    w.adminBtn = button(w.header, 180, 54, col::panel2(), LV_SYMBOL_SETTINGS " מנהל", &font_he_20,
                        onAdmin, nullptr, &w.adminText);
}

// ----------------------------------------------------------------------------- alert banner
static void onAlertClose(lv_event_t*) {
    app::state().alert = hmi::Alert{};
    app::state().revision++;
    refresh();
}

static void buildAlert(lv_obj_t* scr) {
    w.alert = box(scr, W - 2 * GAP, LV_SIZE_CONTENT, col::amber(), 12);
    lv_obj_align(w.alert, LV_ALIGN_TOP_MID, 0, HEADER_H + 8);
    lv_obj_set_style_pad_all(w.alert, 14, 0);
    lv_obj_set_style_pad_left(w.alert, 80, 0);           // room for the close button (left, RTL end)
    w.alertText = label(w.alert, &font_he_26, col::text(), "");
    lv_label_set_long_mode(w.alertText, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(w.alertText, W - 2 * GAP - 80 - 14);
    lv_obj_t* x = button(w.alert, 56, 56, lv_color_hex(0x000000), LV_SYMBOL_CLOSE, &font_he_26, onAlertClose, nullptr);
    lv_obj_set_style_bg_opa(x, LV_OPA_20, 0);
    lv_obj_add_flag(x, LV_OBJ_FLAG_FLOATING);
    lv_obj_align(x, LV_ALIGN_LEFT_MID, -66, 0);
    setHidden(w.alert, true);
}

// ----------------------------------------------------------------------------- work tab
static void doToggleRun(void*) { app::send(protocol::cmdSetActive(!app::state().active)); }
static void onRun(lv_event_t*) { doToggleRun(nullptr); }

static void doResetSheets(void*) { app::send(protocol::cmdResetSheetCount()); }
static void onResetSheets(lv_event_t*) {
    confirm("לאפס את מונה הדפים?", "איפוס", col::accent(), doResetSheets, nullptr);
}

static lv_obj_t* tile(lv_obj_t* parent, int width, int height, const char* caption) {
    lv_obj_t* t = box(parent, width, height, col::panel());
    lv_obj_set_style_pad_all(t, 14, 0);
    lv_obj_t* c = label(t, &font_he_20, col::muted(), caption);
    lv_obj_align(c, LV_ALIGN_TOP_RIGHT, 0, 0);
    return t;
}

static void buildWork(lv_obj_t* tab) {
    rowFlex(tab, LV_FLEX_ALIGN_START, GAP);

    // run button column (right side in RTL)
    lv_obj_t* left = box(tab, 400, BODY_H - 2 * GAP, col::bg(), 0);
    colFlex(left, LV_FLEX_ALIGN_CENTER, 12);
    w.runBtn = button(left, 380, 300, col::green(), "", &font_he_bold_56, onRun, nullptr, &w.runText);
    lv_obj_set_style_radius(w.runBtn, 24, 0);
    w.runHint = label(left, &font_he_20, col::muted(), "");

    // tiles 2 x 2
    lv_obj_t* grid = box(tab, W - 400 - 3 * GAP, BODY_H - 2 * GAP, col::bg(), 0);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_column(grid, GAP, 0);
    lv_obj_set_style_pad_row(grid, GAP, 0);
    const int gw = W - 400 - 3 * GAP;                      // grid width
    const int tw = (gw - GAP) / 2, th = (BODY_H - 2 * GAP - GAP) / 2;
    const int eyeW = 200, gunsW = gw - GAP - eyeW;

    lv_obj_t* sp = tile(grid, tw, th, "מהירות");
    w.speedValue = label(sp, &font_he_bold_84, col::text(), "0");
    lv_obj_align(w.speedValue, LV_ALIGN_CENTER, 0, 6);
    w.speedSub = label(sp, &font_he_20, col::muted(), "מ' לדקה");
    lv_obj_align(w.speedSub, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_t* sh = tile(grid, tw, th, "מונה דפים");
    w.sheetsValue = label(sh, &font_he_bold_56, col::text(), "0");
    lv_obj_align(w.sheetsValue, LV_ALIGN_CENTER, 0, -6);
    w.sheetsReset = button(sh, 140, 46, col::panel2(), "איפוס", &font_he_20, onResetSheets, nullptr);
    lv_obj_align(w.sheetsReset, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_t* ey = tile(grid, eyeW, th, "עין");
    lv_obj_t* eyeRow = box(ey, eyeW - 28, 80, col::panel(), 0);
    lv_obj_align(eyeRow, LV_ALIGN_CENTER, 0, 10);
    colFlex(eyeRow, LV_FLEX_ALIGN_CENTER, 8);
    lv_obj_set_height(eyeRow, 130);
    w.eyeDot = box(eyeRow, 64, 64, col::grey(), LV_RADIUS_CIRCLE);
    w.eyeText = label(eyeRow, &font_he_bold_26, col::text(), "אין דף");

    lv_obj_t* gu = tile(grid, gunsW, th, "אקדחים");
    lv_obj_t* gunRow = box(gu, LV_SIZE_CONTENT, 120, col::panel(), 0);
    rowFlex(gunRow, LV_FLEX_ALIGN_CENTER, 10);
    lv_obj_align(gunRow, LV_ALIGN_CENTER, 0, 14);
    for (int g = 0; g < hmi::NUM_GUNS; ++g) {
        lv_obj_t* cell = box(gunRow, 74, 116, col::panel(), 0);
        colFlex(cell, LV_FLEX_ALIGN_CENTER, 6);
        w.gunBox[g] = box(cell, 60, 60, col::grey(), 10);
        char n[4];
        snprintf(n, sizeof(n), "%d", g + 1);
        lv_obj_center(label(w.gunBox[g], &font_he_bold_34, col::text(), n));
        w.gunType[g] = label(cell, &font_he_20, col::muted(), "ללא");
    }
}

// ----------------------------------------------------------------------------- tests tab
static int s_testing = -1;     // gun under test (0-based), -1 = none (screen side only)

static void onTest(lv_event_t* e) {
    int g = (int)(intptr_t)lv_event_get_user_data(e);
    app::send(protocol::cmdTestOpen(g + 1, app::state().test_duration_ms));
    s_testing = g;
}

static void buildTests(lv_obj_t* tab) {
    colFlex(tab, LV_FLEX_ALIGN_CENTER, 24);
    lv_obj_t* row = box(tab, LV_SIZE_CONTENT, 250, col::bg(), 0);
    rowFlex(row, LV_FLEX_ALIGN_CENTER, 24);
    for (int g = 0; g < hmi::NUM_GUNS; ++g) {
        char t[24];
        snprintf(t, sizeof(t), "אקדח %d", g + 1);
        w.testBtn[g] = button(row, 225, 230, col::accent(), "", &font_he_bold_34, onTest, (void*)(intptr_t)g);
        lv_obj_t* l = lv_obj_get_child(w.testBtn[g], 0);
        lv_label_set_text(l, t);
        lv_obj_align(l, LV_ALIGN_CENTER, 0, -18);
        w.testSub[g] = label(w.testBtn[g], &font_he_20, col::text(), "");
        lv_obj_align(w.testSub[g], LV_ALIGN_CENTER, 0, 30);
    }
    w.testNote = label(tab, &font_he_26, col::muted(), "");
    lv_obj_set_style_text_align(w.testNote, LV_TEXT_ALIGN_CENTER, 0);
}

// ----------------------------------------------------------------------------- number input
// Numeric keypad modal: shows the current value, checks the range, calls back
// with the new value.  Used by the settings and the pattern editor.
static std::function<bool(float, std::string&)> s_numFn;
static float s_numMin = 0, s_numMax = 0;
static int s_numDecimals = 0;

static void numError(const char* msg) {
    lv_label_set_text(w.modalMsg, msg);
    lv_obj_set_style_text_color(w.modalMsg, col::red(), 0);
}

static void onNumKey(lv_event_t* e) {
    lv_obj_t* kb = (lv_obj_t*)lv_event_get_target(e);
    const char* txt = lv_buttonmatrix_get_button_text(kb, lv_buttonmatrix_get_selected_button(kb));
    if (!txt) return;
    if (!strcmp(txt, "אישור")) {
        const char* s = lv_textarea_get_text(w.modalTa);
        char* end = nullptr;
        float v = strtof(s, &end);
        if (!*s || (end && *end)) { numError("ערך לא תקין"); return; }
        if (v < s_numMin - 1e-6f || v > s_numMax + 1e-6f) {
            char m[96];
            snprintf(m, sizeof(m), "מחוץ לטווח: %.*f עד %.*f", s_numDecimals, s_numMin, s_numDecimals, s_numMax);
            numError(m);
            return;
        }
        std::string why;
        auto fn = s_numFn;
        if (fn && !fn(v, why)) { numError(why.c_str()); return; }
        closeModal();
        refresh();
    } else if (!strcmp(txt, "ביטול")) {
        closeModal();
    } else if (!strcmp(txt, LV_SYMBOL_BACKSPACE)) {
        lv_textarea_delete_char(w.modalTa);
    } else if (!strcmp(txt, ".")) {
        if (s_numDecimals > 0 && !strchr(lv_textarea_get_text(w.modalTa), '.')) lv_textarea_add_text(w.modalTa, ".");
    } else {
        lv_textarea_add_text(w.modalTa, txt);
    }
}

// fn returns false and fills `why` to keep the keypad open with an error.
static void numberInput(const char* title, float value, float minV, float maxV, int decimals,
                        std::function<bool(float, std::string&)> fn) {
    static const char* keys[] = {"1", "2", "3", "\n", "4", "5", "6", "\n", "7", "8", "9", "\n",
                                 ".", "0", LV_SYMBOL_BACKSPACE, "\n", "ביטול", "אישור", ""};
    s_numFn = std::move(fn);
    s_numMin = minV; s_numMax = maxV; s_numDecimals = decimals;
    lv_obj_t* card = modalFrame(480, 580);
    colFlex(card, LV_FLEX_ALIGN_START, 8);
    label(card, &font_he_bold_26, col::text(), title);
    char r[96];
    snprintf(r, sizeof(r), "טווח: %.*f עד %.*f", decimals, minV, decimals, maxV);
    w.modalMsg = label(card, &font_he_20, col::muted(), r);
    w.modalTa = lv_textarea_create(card);
    lv_textarea_set_one_line(w.modalTa, true);
    lv_textarea_set_max_length(w.modalTa, 10);
    lv_obj_set_width(w.modalTa, 300);
    lv_obj_set_style_base_dir(w.modalTa, LV_BASE_DIR_LTR, 0);
    lv_obj_set_style_text_font(w.modalTa, &font_he_bold_34, 0);
    lv_obj_set_style_text_align(w.modalTa, LV_TEXT_ALIGN_CENTER, 0);
    char v[24];
    snprintf(v, sizeof(v), "%.*f", decimals, value);
    lv_textarea_set_text(w.modalTa, v);
    lv_obj_t* kb = lv_buttonmatrix_create(card);
    lv_buttonmatrix_set_map(kb, keys);
    lv_obj_set_size(kb, 420, 380);
    lv_obj_set_style_base_dir(kb, LV_BASE_DIR_LTR, 0);      // keypad digits in the usual order
    lv_obj_set_style_text_font(kb, &font_he_bold_26, 0);
    lv_obj_set_style_bg_opa(kb, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(kb, 0, 0);
    lv_obj_set_style_bg_color(kb, col::panel(), LV_PART_ITEMS);
    lv_obj_set_style_text_color(kb, col::text(), LV_PART_ITEMS);
    lv_obj_add_event_cb(kb, onNumKey, LV_EVENT_VALUE_CHANGED, nullptr);
}

// Two- or three-way choice modal.
static std::function<void(int)> s_choiceFn;
static void onChoice(lv_event_t* e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    auto fn = s_choiceFn;
    closeModal();
    if (fn) fn(i);
    refresh();
}

static void choice(const char* title, const std::vector<const char*>& options, int current,
                   std::function<void(int)> fn) {
    s_choiceFn = std::move(fn);
    lv_obj_t* card = modalFrame(560, 140 + 86 * (int)options.size());
    colFlex(card, LV_FLEX_ALIGN_START, 12);
    label(card, &font_he_bold_26, col::text(), title);
    for (size_t i = 0; i < options.size(); ++i)
        button(card, 500, 74, (int)i == current ? col::accent() : col::panel(), options[i], &font_he_bold_26,
               onChoice, (void*)(intptr_t)i);
    button(card, 500, 60, col::grey(), "ביטול", &font_he_26, onModalCancel, nullptr);
}

// Editing needs admin mode; without it, offer the admin prompt.
static bool needAdmin() {
    if (app::state().admin) return false;
    openAdminPrompt();
    lv_label_set_text(w.modalMsg, "שינוי דורש מצב מנהל — הקש סיסמה (1234)");
    return true;
}

// ----------------------------------------------------------------------------- patterns tab
// Overview: one lane per gun (tap = open the gun).  Editor: type, drop size,
// a row per segment (start / end / spacing, delete), add, clear.  Every
// accepted change is sent at once as a full set_pattern, like the PC editor.
static constexpr int LANE_W = W - 2 * GAP - 190 - 36;
static constexpr int ED_LANE_W = W - 2 * GAP - 28;
static int s_editGun = -1;                    // gun open in the editor, -1 = overview
static std::string s_editSig;

static float laneScale(const hmi::GunPattern* only) {
    float maxMm = 100;
    const auto& st = app::state();
    for (int g = 0; g < hmi::NUM_GUNS; ++g) {
        const hmi::GunPattern& p = only ? *only : st.pattern[g];
        for (const auto& e : p.elements) if (e.end_mm > maxMm) maxMm = e.end_mm;
        if (only) break;
    }
    return maxMm * 1.1f;
}

static void drawLane(lv_obj_t* lane, int laneW, const hmi::GunPattern& p, float maxMm) {
    lv_obj_clean(lane);
    if (p.type == hmi::PatternType::None) return;
    for (const auto& e : p.elements) {
        int x0 = (int)(e.start_mm / maxMm * laneW), x1 = (int)(e.end_mm / maxMm * laneW);
        if (p.type == hmi::PatternType::Lines) {
            lv_obj_t* seg = box(lane, LV_MAX(x1 - x0, 3), 28, col::lines(), 4);
            lv_obj_set_pos(seg, x0, 8);
        } else {
            float step = e.spacing_mm > 0 ? e.spacing_mm : 5;
            int n = 0;
            for (float mm = e.start_mm; mm <= e.end_mm + 0.01f && n < 400; mm += step, ++n) {
                lv_obj_t* d = box(lane, 6, 6, col::dots(), LV_RADIUS_CIRCLE);
                lv_obj_set_pos(d, (int)(mm / maxMm * laneW) - 3, 19);
            }
        }
    }
}

static void onLane(lv_event_t* e) {
    s_editGun = (int)(intptr_t)lv_event_get_user_data(e);
    s_editSig.clear();
    refresh();
}

static void buildPatterns(lv_obj_t* tab) {
    w.patOverview = box(tab, W - 2 * GAP, BODY_H - 2 * GAP, col::bg(), 0);
    colFlex(w.patOverview, LV_FLEX_ALIGN_START, 10);
    for (int g = 0; g < hmi::NUM_GUNS; ++g) {
        lv_obj_t* row = box(w.patOverview, W - 2 * GAP, 82, col::panel());
        lv_obj_set_style_pad_hor(row, 14, 0);
        rowFlex(row, LV_FLEX_ALIGN_START, 18);
        lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(row, col::panel2(), LV_STATE_PRESSED);
        lv_obj_add_event_cb(row, onLane, LV_EVENT_CLICKED, (void*)(intptr_t)g);
        w.laneTitle[g] = label(row, &font_he_bold_26, col::text(), "");
        lv_obj_set_width(w.laneTitle[g], 170);
        w.lane[g] = box(row, LANE_W, 44, col::panel2(), 6);
        lv_obj_set_style_base_dir(w.lane[g], LV_BASE_DIR_LTR, 0);   // 0 mm on the left, like the PC editor
        lv_obj_remove_flag(w.lane[g], LV_OBJ_FLAG_CLICKABLE);
    }
    w.patScale = label(w.patOverview, &font_he_20, col::muted(), "");
    lv_obj_set_width(w.patScale, W - 2 * GAP);
    lv_obj_set_style_text_align(w.patScale, LV_TEXT_ALIGN_CENTER, 0);

    w.patEditor = box(tab, W - 2 * GAP, BODY_H - 2 * GAP, col::bg(), 0);
    setHidden(w.patEditor, true);
}

// --- editor actions (gun = s_editGun) ---
static hmi::GunPattern editCopy() { return app::state().pattern[s_editGun]; }

static bool commit(hmi::GunPattern p, std::string& why) {
    std::sort(p.elements.begin(), p.elements.end(),
              [](const hmi::PatternElement& a, const hmi::PatternElement& b) { return a.start_mm < b.start_mm; });
    if (!protocol::validatePattern(p, why)) return false;
    app::state().pattern[s_editGun] = p;      // optimistic; a rejection re-sends the old pattern
    app::state().revision++;
    app::send(protocol::cmdSetPattern(s_editGun + 1, p));
    return true;
}

static void showEditError(const std::string& why) {
    if (w.edMsg) {
        lv_label_set_text(w.edMsg, why.c_str());
        lv_obj_set_style_text_color(w.edMsg, col::red(), 0);
    }
}

static void onEdBack(lv_event_t*) { s_editGun = -1; refresh(); }

static void onEdType(lv_event_t* e) {
    if (needAdmin()) return;
    hmi::GunPattern p = editCopy();
    p.type = (hmi::PatternType)(intptr_t)lv_event_get_user_data(e);
    if (p.type == hmi::PatternType::None) p.elements.clear();
    for (auto& el : p.elements)
        if (p.type == hmi::PatternType::Dots && el.spacing_mm <= 0) el.spacing_mm = 5;
    if (p.type != hmi::PatternType::None && p.elements.empty()) p.elements.push_back({50, 80, p.type == hmi::PatternType::Dots ? 5.0f : 0.0f});
    std::string why;
    if (!commit(p, why)) showEditError(why);
    refresh();
}

static void onEdDrop(lv_event_t*) {
    if (needAdmin()) return;
    numberInput("גודל טיפה (זמן פתיחה, מ\"ש)", editCopy().on_timeout_ms, 0.2f, 50.0f, 2,
                [](float v, std::string& why) { hmi::GunPattern p = editCopy(); p.on_timeout_ms = v; return commit(p, why); });
}

void editPatternValue(int idx, int field) {                     // field: 0 start, 1 end, 2 spacing
    if (needAdmin()) return;
    hmi::GunPattern p = editCopy();
    if (idx >= (int)p.elements.size()) return;
    const hmi::PatternElement& el = p.elements[idx];
    static const char* titles[3] = {"תחילת מקטע (מ\"מ)", "סוף מקטע (מ\"מ)", "מרווח בין נקודות (מ\"מ)"};
    float cur = field == 0 ? el.start_mm : field == 1 ? el.end_mm : el.spacing_mm;
    float lo = field == 2 ? 0.5f : 0.0f, hi = field == 2 ? 500.0f : 5000.0f;
    numberInput(titles[field], cur, lo, hi, 1, [idx, field](float v, std::string& why) {
        hmi::GunPattern q = editCopy();
        if (idx >= (int)q.elements.size()) { why = "המקטע השתנה — נסה שוב"; return false; }
        hmi::PatternElement& t = q.elements[idx];
        (field == 0 ? t.start_mm : field == 1 ? t.end_mm : t.spacing_mm) = v;
        return commit(q, why);
    });
}

static void onEdValue(lv_event_t* e) {
    intptr_t code = (intptr_t)lv_event_get_user_data(e);
    editPatternValue((int)(code / 3), (int)(code % 3));
}

static void onEdDelete(lv_event_t* e) {
    if (needAdmin()) return;
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    hmi::GunPattern p = editCopy();
    if (idx >= (int)p.elements.size()) return;
    p.elements.erase(p.elements.begin() + idx);
    std::string why;
    if (!commit(p, why)) showEditError(why);
    refresh();
}

static void onEdAdd(lv_event_t*) {
    if (needAdmin()) return;
    hmi::GunPattern p = editCopy();
    if (p.type == hmi::PatternType::None) return;
    if ((int)p.elements.size() >= hmi::MAX_ELEMENTS) { showEditError("הגעת למספר המקטעים המרבי (64)"); return; }
    float end = 0;                                              // after the last segment, 30 mm long
    for (const auto& el : p.elements) end = LV_MAX(end, el.end_mm);
    float start = end > 0 ? end + 20 : 50;
    p.elements.push_back({start, start + 30, p.type == hmi::PatternType::Dots ? 5.0f : 0.0f});
    std::string why;
    if (!commit(p, why)) showEditError(why);
    refresh();
}

static void doClear(void*) {
    hmi::GunPattern p = editCopy();
    p.elements.clear();
    p.type = hmi::PatternType::None;
    std::string why;
    commit(p, why);
}
static void onEdClear(lv_event_t*) {
    if (needAdmin()) return;
    char q[96];
    snprintf(q, sizeof(q), "למחוק את כל המקטעים של אקדח %d?", s_editGun + 1);
    confirm(q, "מחק", col::red(), doClear, nullptr);
}

static void fillEditor() {
    const auto& st = app::state();
    const hmi::GunPattern& p = st.pattern[s_editGun];
    std::string sig = std::to_string(s_editGun) + (st.admin ? "A" : "V") + std::to_string((int)p.type) + ";" +
                      std::to_string(p.on_timeout_ms);
    for (const auto& e : p.elements)
        sig += ";" + std::to_string(e.start_mm) + "," + std::to_string(e.end_mm) + "," + std::to_string(e.spacing_mm);
    if (sig == s_editSig) return;
    s_editSig = sig;

    lv_obj_t* ed = w.patEditor;
    lv_obj_clean(ed);
    colFlex(ed, LV_FLEX_ALIGN_START, 10);
    const bool admin = st.admin;
    const bool dots = p.type == hmi::PatternType::Dots;
    char t[96];

    // row 1: back, title, type, drop size
    lv_obj_t* r1 = box(ed, W - 2 * GAP, 64, col::bg(), 0);
    rowFlex(r1, LV_FLEX_ALIGN_START, 12);
    snprintf(t, sizeof(t), "אקדח %d", s_editGun + 1);
    lv_obj_t* title = label(r1, &font_he_bold_34, col::text(), t);
    lv_obj_set_width(title, 150);
    static const hmi::PatternType types[3] = {hmi::PatternType::None, hmi::PatternType::Lines, hmi::PatternType::Dots};
    for (auto ty : types) {
        button(r1, 130, 58, p.type == ty ? typeColor(ty) : col::panel(), typeName(ty), &font_he_bold_26,
               onEdType, (void*)(intptr_t)ty);
    }
    lv_obj_t* spacer = box(r1, 10, 10, col::bg(), 0);
    lv_obj_set_flex_grow(spacer, 1);
    if (dots) {
        snprintf(t, sizeof(t), "טיפה %.2f מ\"ש", p.on_timeout_ms);
        button(r1, 210, 58, col::panel2(), t, &font_he_bold_26, onEdDrop, nullptr);
    }
    button(r1, 130, 58, col::grey(), LV_SYMBOL_LEFT " חזרה", &font_he_bold_26, onEdBack, nullptr);

    // row 2: preview
    lv_obj_t* lane = box(ed, ED_LANE_W + 28, 46, col::panel2(), 6);
    lv_obj_set_style_pad_hor(lane, 14, 0);
    lv_obj_set_style_base_dir(lane, LV_BASE_DIR_LTR, 0);
    drawLane(lane, ED_LANE_W, p, laneScale(&p));

    // row 3: segment list
    lv_obj_t* list = box(ed, W - 2 * GAP, 200, col::panel());
    lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(list, 8, 0);
    colFlex(list, LV_FLEX_ALIGN_START, 6);
    if (p.type == hmi::PatternType::None) {
        label(list, &font_he_26, col::muted(), "אקדח לא בשימוש. בחר 'קווים' או 'נקודות' כדי להוסיף מקטעים.");
    }
    for (size_t i = 0; i < p.elements.size(); ++i) {
        const auto& el = p.elements[i];
        lv_obj_t* row = box(list, W - 2 * GAP - 16, 58, col::panel(), 0);
        rowFlex(row, LV_FLEX_ALIGN_START, 10);
        snprintf(t, sizeof(t), "%u", (unsigned)(i + 1));
        lv_obj_t* n = label(row, &font_he_bold_26, col::muted(), t);
        lv_obj_set_width(n, 40);
        const float vals[3] = {el.start_mm, el.end_mm, el.spacing_mm};
        static const char* caps[3] = {"התחלה", "סוף", "מרווח"};
        for (int f = 0; f < (dots ? 3 : 2); ++f) {
            snprintf(t, sizeof(t), "%s  %.1f", caps[f], vals[f]);
            button(row, 230, 54, col::panel2(), t, &font_he_26, onEdValue, (void*)(intptr_t)(i * 3 + f));
        }
        snprintf(t, sizeof(t), "אורך %.1f", el.end_mm - el.start_mm);
        lv_obj_t* len = label(row, &font_he_20, col::muted(), t);
        lv_obj_set_flex_grow(len, 1);
        lv_obj_t* del = button(row, 64, 54, col::red(), LV_SYMBOL_TRASH, &font_he_26, onEdDelete, (void*)(intptr_t)i);
        setHidden(del, !admin);
    }

    // row 4: add, clear, message
    lv_obj_t* r4 = box(ed, W - 2 * GAP, 56, col::bg(), 0);
    rowFlex(r4, LV_FLEX_ALIGN_START, 12);
    lv_obj_t* add = button(r4, 200, 54, col::accent(), LV_SYMBOL_PLUS " הוסף מקטע", &font_he_bold_26, onEdAdd, nullptr);
    lv_obj_t* clr = button(r4, 160, 54, col::panel2(), LV_SYMBOL_TRASH " נקה הכל", &font_he_26, onEdClear, nullptr);
    setEnabled(add, p.type != hmi::PatternType::None);
    setEnabled(clr, !p.elements.empty());
    w.edMsg = label(r4, &font_he_20, col::muted(),
                    admin ? "לחיצה על ערך משנה אותו. השינוי נשלח לבקר מיד."
                          : "צפייה בלבד — לחיצה על ערך תבקש סיסמת מנהל.");
    lv_obj_set_flex_grow(w.edMsg, 1);
    lv_label_set_long_mode(w.edMsg, LV_LABEL_LONG_WRAP);
}

static void fillPatterns() {
    setHidden(w.patOverview, s_editGun >= 0);
    setHidden(w.patEditor, s_editGun < 0);
    if (s_editGun >= 0) { fillEditor(); return; }
    s_editSig.clear();
    w.edMsg = nullptr;

    const auto& st = app::state();
    std::string sig;
    for (const auto& p : st.pattern) {
        sig += std::to_string((int)p.type) + ";";
        for (const auto& e : p.elements)
            sig += std::to_string(e.start_mm) + "," + std::to_string(e.end_mm) + "," + std::to_string(e.spacing_mm) + ";";
    }
    if (sig == s_patSig) return;
    s_patSig = sig;
    float maxMm = laneScale(nullptr);
    for (int g = 0; g < hmi::NUM_GUNS; ++g) {
        const auto& p = st.pattern[g];
        char t[48];
        snprintf(t, sizeof(t), "%d · %s", g + 1, typeName(p.type));
        lv_label_set_text(w.laneTitle[g], t);
        drawLane(w.lane[g], LANE_W, p, maxMm);
    }
    char s[256];
    snprintf(s, sizeof(s), "סרגל: 0 עד %.0f מ\"מ מתחילת הדף (משמאל לימין) · לחיצה על אקדח פותחת אותו", maxMm);
    lv_label_set_text(w.patScale, s);
}

// ----------------------------------------------------------------------------- settings tab
// Tap a value to change it (admin).  Same ranges as the PC GUI; the
// controller checks again and re-sends the old value if it rejects one.
enum SetId { S_PPM, S_MINSPD, S_OFFSET, S_DEBOUNCE, S_PICK, S_HOLD, S_ENCODER, S_INVERT, S_PAPER, S_TEST, S_COUNT };
static const char* const kSetNames[S_COUNT] = {
    "פולסים למ\"מ", "מהירות מינימום (מ\"מ/שנ')", "מרחק עין מתחילת הדף (מ\"מ)", "סינון עין (מ\"ש)",
    "זרם משיכה (A)", "זרם החזקה (A)", "מקור אנקודר", "היפוך לוגיקת עין", "אורך דף לקליברציה (מ\"מ)",
    "משך בדיקת אקדח (שנ')"};

static bool sendConfig(const char* key, float v, std::string&) {
    hmi::Config& c = app::state().config;                 // optimistic local update
    if (!strcmp(key, "pulses_per_mm")) c.pulses_per_mm = v;
    else if (!strcmp(key, "min_speed_mm_s")) c.min_speed_mm_s = v;
    else if (!strcmp(key, "photocell_offset_mm")) c.photocell_offset_mm = v;
    else if (!strcmp(key, "debounce_ms")) c.debounce_ms = v;
    else if (!strcmp(key, "pick_current_a")) c.pick_current_a = v;
    else if (!strcmp(key, "hold_current_a")) c.hold_current_a = v;
    else if (!strcmp(key, "calib_paper_mm")) c.calib_paper_mm = v;
    app::state().revision++;
    if (!strcmp(key, "debounce_ms")) app::send(protocol::cmdSetConfigInt(key, (int)v));
    else app::send(protocol::cmdSetConfig(key, v));
    return true;
}

void editSetting(int id) {
    if (needAdmin()) return;
    const hmi::Config& c = app::state().config;
    switch ((SetId)id) {
        case S_PPM:      numberInput(kSetNames[S_PPM], c.pulses_per_mm, 0.01f, 1000, 4,
                                     [](float v, std::string& w_) { return sendConfig("pulses_per_mm", v, w_); }); break;
        case S_MINSPD:   numberInput(kSetNames[S_MINSPD], c.min_speed_mm_s, 0, 2000, 0,
                                     [](float v, std::string& w_) { return sendConfig("min_speed_mm_s", v, w_); }); break;
        case S_OFFSET:   numberInput(kSetNames[S_OFFSET], c.photocell_offset_mm, 0, 2000, 1,
                                     [](float v, std::string& w_) { return sendConfig("photocell_offset_mm", v, w_); }); break;
        case S_DEBOUNCE: numberInput(kSetNames[S_DEBOUNCE], c.debounce_ms, 0, 1000, 0,
                                     [](float v, std::string& w_) { return sendConfig("debounce_ms", v, w_); }); break;
        case S_PICK:     numberInput(kSetNames[S_PICK], c.pick_current_a, 0.1f, 1.5f, 2, [](float v, std::string& why) {
                             if (v <= app::state().config.hold_current_a) { why = "זרם המשיכה חייב להיות גדול מזרם ההחזקה"; return false; }
                             return sendConfig("pick_current_a", v, why); }); break;
        case S_HOLD:     numberInput(kSetNames[S_HOLD], c.hold_current_a, 0.05f, 0.5f, 2, [](float v, std::string& why) {
                             if (v >= app::state().config.pick_current_a) { why = "זרם ההחזקה חייב להיות קטן מזרם המשיכה"; return false; }
                             return sendConfig("hold_current_a", v, why); }); break;
        case S_PAPER:    numberInput(kSetNames[S_PAPER], c.calib_paper_mm, 10, 2000, 1,
                                     [](float v, std::string& w_) { return sendConfig("calib_paper_mm", v, w_); }); break;
        case S_ENCODER:  choice(kSetNames[S_ENCODER], {"כניסה מהירה 5V (CN7)", "כניסת 24V (כניסה 4)"}, c.encoder_source, [](int i) {
                             app::state().config.encoder_source = i; app::state().revision++;
                             app::send(protocol::cmdSetConfigInt("encoder_source", i)); }); break;
        case S_INVERT:   choice("לוגיקת עין", {"רגילה — דף = יש 24V", "הפוכה — דף = אין 24V"}, c.photocell_invert ? 1 : 0, [](int i) {
                             app::state().config.photocell_invert = i == 1; app::state().revision++;
                             app::send(protocol::cmdSetConfigBool("photocell_invert", i == 1)); }); break;
        case S_TEST:     numberInput(kSetNames[S_TEST], app::state().test_duration_ms / 1000.0f, 1, 30, 0, [](float v, std::string&) {
                             app::state().test_duration_ms = (uint32_t)(v * 1000); app::state().revision++; return true; }); break;
        default: break;
    }
}

static void onSetting(lv_event_t* e) { editSetting((int)(intptr_t)lv_event_get_user_data(e)); }

void openPatternEditor(int gun) {
    s_editGun = gun;
    s_editSig.clear();
    refresh();
}

static void doCalibArm(void*) { app::send(protocol::cmdCalibArm(app::state().config.calib_paper_mm)); }
static void onCalib(lv_event_t*) {
    if (app::state().calibrating) { app::send(protocol::cmdCalibCancel()); return; }   // cancel needs no admin
    if (needAdmin()) return;
    char q[200];
    snprintf(q, sizeof(q), "להתחיל קליברציה?\nהדבק יושבת. העבר דף אחד באורך %.0f מ\"מ מול העין.",
             app::state().config.calib_paper_mm);
    confirm(q, "התחל", col::accent(), doCalibArm, nullptr);
}

static void buildSettings(lv_obj_t* tab) {
    lv_obj_set_flex_flow(tab, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_column(tab, GAP, 0);
    lv_obj_set_style_pad_row(tab, 6, 0);
    const int cw = (W - 3 * GAP) / 2;
    for (int i = 0; i < S_COUNT; ++i) {
        lv_obj_t* r = lv_button_create(tab);
        lv_obj_set_size(r, cw, 58);
        lv_obj_set_style_bg_color(r, col::panel(), 0);
        lv_obj_set_style_bg_color(r, col::panel2(), LV_STATE_PRESSED);
        lv_obj_set_style_radius(r, 12, 0);
        lv_obj_set_style_shadow_width(r, 0, 0);
        lv_obj_set_style_pad_hor(r, 16, 0);
        rowFlex(r, LV_FLEX_ALIGN_START, 10);
        lv_obj_add_event_cb(r, onSetting, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        lv_obj_t* n = label(r, &font_he_20, col::muted(), kSetNames[i]);
        lv_obj_set_flex_grow(n, 1);
        w.setValue[i] = label(r, &font_he_bold_26, col::text(), "");
    }
    w.calibBtn = button(tab, cw, 58, col::accent(), "", &font_he_bold_26, onCalib, nullptr, &w.calibText);
    w.setNote = label(tab, &font_he_20, col::muted(), "");
    lv_obj_set_width(w.setNote, W - 2 * GAP);
}

static void fillSettings() {
    const hmi::State& st = app::state();
    const auto& c = st.config;
    char b[48];
    auto set = [&](int i, const char* fmt, double v) { snprintf(b, sizeof(b), fmt, v); lv_label_set_text(w.setValue[i], b); };
    set(S_PPM, "%.4f", c.pulses_per_mm);
    set(S_MINSPD, "%.0f", c.min_speed_mm_s);
    set(S_OFFSET, "%.1f", c.photocell_offset_mm);
    set(S_DEBOUNCE, "%.0f", c.debounce_ms);
    set(S_PICK, "%.2f", c.pick_current_a);
    set(S_HOLD, "%.2f", c.hold_current_a);
    lv_label_set_text(w.setValue[S_ENCODER], c.encoder_source ? "כניסת 24V" : "מהירה 5V");
    lv_label_set_text(w.setValue[S_INVERT], c.photocell_invert ? "הפוכה" : "רגילה");
    set(S_PAPER, "%.0f", c.calib_paper_mm);
    set(S_TEST, "%.0f", st.test_duration_ms / 1000.0);
    for (int i = 0; i < S_COUNT; ++i) lv_obj_set_style_text_color(w.setValue[i], st.admin ? col::text() : col::muted(), 0);
    lv_label_set_text(w.calibText, st.calibrating ? LV_SYMBOL_CLOSE " בטל קליברציה" : "קליברציה של האנקודר");
    lv_obj_set_style_bg_color(w.calibBtn, st.calibrating ? col::amber() : col::accent(), 0);
    setEnabled(w.calibBtn, st.linked && !st.fault);
    lv_label_set_text(w.setNote, st.admin ? "לחיצה על הגדרה משנה אותה. השינוי נשלח לבקר מיד ונשמר בתוכנית הפעילה."
                                          : "שינוי הגדרות דורש מצב מנהל — לחיצה על הגדרה תבקש סיסמה.");
}

// ----------------------------------------------------------------------------- text input (program names)
// On-screen keyboard with Hebrew (Israeli layout), digits and Latin pages.
// Program names are stored in 31 bytes on the controller, so the keyboard
// never lets the name grow beyond that (about 15 Hebrew letters) and never
// cuts a letter in half.
static constexpr size_t NAME_MAX_BYTES = 31;
static std::function<bool(const std::string&, std::string&)> s_textFn;
static lv_obj_t* s_textKb = nullptr;

static const char* kbHebrew[] = {
    "ק", "ר", "א", "ט", "ו", "ן", "ם", "פ", LV_SYMBOL_BACKSPACE, "\n",
    "ש", "ד", "ג", "כ", "ע", "י", "ח", "ל", "ך", "ף", "\n",
    "ז", "ס", "ב", "ה", "נ", "מ", "צ", "ת", "ץ", "\n",
    "123", "ABC", "רווח", "-", ".", "ביטול", "אישור", ""};
static const char* kbDigits[] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", LV_SYMBOL_BACKSPACE, "\n",
    "-", "_", ".", ",", "/", "(", ")", "x", "\"", "'", "\n",
    "+", "#", "%", "&", ":", "*", "=", "\n",
    "אבג", "ABC", "רווח", "ביטול", "אישור", ""};
static const char* kbLatin[] = {
    "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", LV_SYMBOL_BACKSPACE, "\n",
    "A", "S", "D", "F", "G", "H", "J", "K", "L", "\n",
    "Z", "X", "C", "V", "B", "N", "M", "\n",
    "אבג", "123", "רווח", "ביטול", "אישור", ""};

// Space bar three keys wide.
static void setKbMap(lv_obj_t* kb, const char** map) {
    lv_buttonmatrix_set_map(kb, map);
    uint32_t id = 0;
    for (const char** k = map; **k; ++k) {
        if (!strcmp(*k, "\n")) continue;
        if (!strcmp(*k, "רווח")) lv_buttonmatrix_set_button_width(kb, id, 3);
        ++id;
    }
}

static void textMsg(const char* msg, bool error) {
    lv_label_set_text(w.modalMsg, msg);
    lv_obj_set_style_text_color(w.modalMsg, error ? col::red() : col::muted(), 0);
}

static std::string trimmed(const char* s) {
    std::string t(s);
    size_t a = t.find_first_not_of(' '), b = t.find_last_not_of(' ');
    return a == std::string::npos ? std::string() : t.substr(a, b - a + 1);
}

static void onTextKey(lv_event_t* e) {
    lv_obj_t* kb = (lv_obj_t*)lv_event_get_target(e);
    const char* txt = lv_buttonmatrix_get_button_text(kb, lv_buttonmatrix_get_selected_button(kb));
    if (!txt) return;
    if (!strcmp(txt, "אישור")) {
        std::string name = trimmed(lv_textarea_get_text(w.modalTa));
        if (name.empty()) { textMsg("הקלד שם", true); return; }
        std::string why;
        auto fn = s_textFn;
        if (fn && !fn(name, why)) { if (!why.empty()) textMsg(why.c_str(), true); return; }
        if (w.modal && fn) closeModal();         // fn may have opened another dialog
        refresh();
    } else if (!strcmp(txt, "ביטול")) {
        closeModal();
    } else if (!strcmp(txt, LV_SYMBOL_BACKSPACE)) {
        lv_textarea_delete_char(w.modalTa);       // removes one whole letter (UTF-8 aware)
        textMsg("", false);
    } else if (!strcmp(txt, "123")) { setKbMap(kb, kbDigits);
    } else if (!strcmp(txt, "ABC")) { setKbMap(kb, kbLatin);
    } else if (!strcmp(txt, "אבג")) { setKbMap(kb, kbHebrew);
    } else {
        if (!strcmp(txt, "רווח")) txt = " ";
        if (strlen(lv_textarea_get_text(w.modalTa)) + strlen(txt) > NAME_MAX_BYTES) {
            textMsg("השם ארוך מדי (עד כ-15 אותיות בעברית)", true);
            return;
        }
        lv_textarea_add_text(w.modalTa, txt);
        textMsg("", false);
    }
}

static void textInput(const char* title, const char* initial,
                      std::function<bool(const std::string&, std::string&)> fn) {
    s_textFn = std::move(fn);
    lv_obj_t* card = modalFrame(1000, 580);
    colFlex(card, LV_FLEX_ALIGN_START, 8);
    label(card, &font_he_bold_26, col::text(), title);
    w.modalTa = lv_textarea_create(card);
    lv_textarea_set_one_line(w.modalTa, true);
    lv_obj_set_width(w.modalTa, 700);
    lv_obj_set_style_text_font(w.modalTa, &font_he_bold_34, 0);
    lv_obj_set_style_text_align(w.modalTa, LV_TEXT_ALIGN_RIGHT, 0);
    lv_textarea_set_text(w.modalTa, initial);
    w.modalMsg = label(card, &font_he_20, col::muted(), "");
    s_textKb = lv_buttonmatrix_create(card);
    setKbMap(s_textKb, kbHebrew);
    lv_obj_set_style_base_dir(s_textKb, LV_BASE_DIR_LTR, 0);   // keys in the order of a physical Israeli keyboard
    lv_obj_set_size(s_textKb, 960, 400);
    lv_obj_set_style_text_font(s_textKb, &font_he_bold_26, 0);
    lv_obj_set_style_bg_opa(s_textKb, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_textKb, 0, 0);
    lv_obj_set_style_pad_all(s_textKb, 4, 0);
    lv_obj_set_style_bg_color(s_textKb, col::panel(), LV_PART_ITEMS);
    lv_obj_set_style_text_color(s_textKb, col::text(), LV_PART_ITEMS);
    lv_obj_add_event_cb(s_textKb, onTextKey, LV_EVENT_VALUE_CHANGED, nullptr);
}

// --- program actions (admin) ---
static int programIdByName(const std::string& name) {
    for (const auto& p : app::state().programs) if (p.name == name) return p.id;
    return 0;
}

static std::string s_pendingName;
static int s_pendingId = 0;
static void doSaveProgram(void*) { app::send(protocol::cmdSaveProgram(s_pendingId, s_pendingName)); }

void programSaveAs() {
    if (needAdmin()) return;
    textInput("שמירה בשם — התוכנית הנוכחית תישמר בשם חדש", "", [](const std::string& name, std::string& why) {
        int id = programIdByName(name);
        if (!id && app::state().programs.size() >= hmi::MAX_PROGRAMS) {
            why = "אין מקום — אפשר עד 20 תוכניות. מחק תוכנית קודם.";
            return false;
        }
        s_pendingName = name;
        s_pendingId = id;
        if (id) {                             // same name exists: ask before overwriting
            static char q[160];
            snprintf(q, sizeof(q), "התוכנית \"%s\" קיימת. להחליף אותה?", name.c_str());
            confirm(q, "החלף", col::amber(), doSaveProgram, nullptr);
            why.clear();
            return false;                     // the confirm dialog replaced the keyboard
        }
        doSaveProgram(nullptr);
        return true;
    });
}

void programNew() {
    if (needAdmin()) return;
    textInput("תוכנית חדשה — נוצרת בלי דפוסים, עם ההגדרות הנוכחיות", "", [](const std::string& name, std::string& why) {
        if (programIdByName(name)) { why = "כבר יש תוכנית בשם הזה"; return false; }
        if (app::state().programs.size() >= hmi::MAX_PROGRAMS) {
            why = "אין מקום — אפשר עד 20 תוכניות. מחק תוכנית קודם.";
            return false;
        }
        hmi::State& st = app::state();
        for (int g = 0; g < hmi::NUM_GUNS; ++g) {            // empty patterns, like the PC GUI
            st.pattern[g] = hmi::GunPattern{};
            app::send(protocol::cmdSetPattern(g + 1, st.pattern[g]));
        }
        st.revision++;
        app::send(protocol::cmdSaveProgram(0, name));
        return true;
    });
}

void programRename() {
    if (needAdmin()) return;
    const hmi::State& st = app::state();
    if (st.active_program <= 0) return;
    textInput("שינוי שם התוכנית הפעילה", st.programName(), [](const std::string& name, std::string& why) {
        int other = programIdByName(name);
        int id = app::state().active_program;
        if (other == id) return true;                         // unchanged
        if (other) { why = "כבר יש תוכנית בשם הזה"; return false; }
        app::send(protocol::cmdRenameProgram(id, name));
        return true;
    });
}

static void doDeleteProgram(void*) { app::send(protocol::cmdDeleteProgram(app::state().active_program)); }
void programDelete() {
    if (needAdmin()) return;
    const hmi::State& st = app::state();
    if (st.active_program <= 0) return;
    if (st.programs.size() <= 1) {
        confirm("זו התוכנית היחידה — אי אפשר למחוק אותה.", "הבנתי", col::grey(), nullptr, nullptr);
        return;
    }
    static char q[160];
    snprintf(q, sizeof(q), "למחוק את התוכנית \"%s\"?\nאחריה תיטען תוכנית אחרת.", st.programName());
    confirm(q, "מחק", col::red(), doDeleteProgram, nullptr);
}

static void onProgSaveAs(lv_event_t*) { programSaveAs(); }
static void onProgNew(lv_event_t*) { programNew(); }
static void onProgRename(lv_event_t*) { programRename(); }
static void onProgDelete(lv_event_t*) { programDelete(); }

// ----------------------------------------------------------------------------- programs tab
static int s_pendingProgram = -1;
static void doLoadProgram(void*) {
    if (s_pendingProgram >= 0) app::send(protocol::cmdLoadProgram(s_pendingProgram));
}

static void onProgram(lv_event_t* e) {
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    const auto& st = app::state();
    if (id == st.active_program) return;
    const char* name = "";
    for (const auto& p : st.programs) if (p.id == id) name = p.name.c_str();
    static char q[200];
    snprintf(q, sizeof(q), "לטעון את התוכנית \"%s\"?", name);
    s_pendingProgram = id;
    confirm(q, "טען", col::accent(), doLoadProgram, nullptr);
}

static void buildPrograms(lv_obj_t* tab) {
    rowFlex(tab, LV_FLEX_ALIGN_START, GAP);
    w.progList = box(tab, 600, BODY_H - 2 * GAP, col::panel());
    lv_obj_add_flag(w.progList, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(w.progList, 10, 0);
    colFlex(w.progList, LV_FLEX_ALIGN_START, 8);

    lv_obj_t* side = box(tab, W - 600 - 3 * GAP, BODY_H - 2 * GAP, col::panel());
    lv_obj_set_style_pad_all(side, 18, 0);
    colFlex(side, LV_FLEX_ALIGN_START, 12);
    label(side, &font_he_20, col::muted(), "תוכנית פעילה");
    w.progCurrent = label(side, &font_he_bold_34, col::text(), "");
    lv_label_set_long_mode(w.progCurrent, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(w.progCurrent, lv_pct(100));
    lv_obj_t* note = label(side, &font_he_20, col::muted(), "לחיצה על תוכנית ברשימה טוענת אותה.");
    lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(note, lv_pct(100));
    lv_obj_t* sp = box(side, 10, 10, col::panel(), 0);
    lv_obj_set_flex_grow(sp, 1);
    const int bw = W - 600 - 3 * GAP - 36;
    w.progBtn[0] = button(side, bw, 56, col::panel2(), LV_SYMBOL_SAVE " שמירה בשם", &font_he_bold_26, onProgSaveAs, nullptr);
    w.progBtn[1] = button(side, bw, 56, col::panel2(), LV_SYMBOL_PLUS " תוכנית חדשה", &font_he_bold_26, onProgNew, nullptr);
    w.progBtn[2] = button(side, bw, 56, col::panel2(), LV_SYMBOL_EDIT " שינוי שם", &font_he_bold_26, onProgRename, nullptr);
    w.progBtn[3] = button(side, bw, 56, col::red(), LV_SYMBOL_TRASH " מחיקה", &font_he_bold_26, onProgDelete, nullptr);
}

static void fillPrograms() {
    const auto& st = app::state();
    std::string sig = std::to_string(st.active_program);
    for (const auto& p : st.programs) sig += "|" + std::to_string(p.id) + ":" + p.name;
    if (sig == s_progSig) return;
    s_progSig = sig;
    lv_obj_clean(w.progList);
    for (const auto& p : st.programs) {
        bool cur = (p.id == st.active_program);
        char t[80];
        snprintf(t, sizeof(t), "%s%s", cur ? LV_SYMBOL_OK "  " : "", p.name.c_str());
        lv_obj_t* b = button(w.progList, lv_pct(100), 70, cur ? col::accent() : col::panel2(), t,
                             &font_he_bold_26, onProgram, (void*)(intptr_t)p.id);
        lv_obj_t* l = lv_obj_get_child(b, 0);
        lv_obj_align(l, LV_ALIGN_RIGHT_MID, -10, 0);
    }
    if (st.programs.empty())
        label(w.progList, &font_he_26, col::muted(), "אין תוכניות");
}

// ----------------------------------------------------------------------------- navigation
static void onNav(lv_event_t* e) { showTab((Tab)(intptr_t)lv_event_get_user_data(e)); }

void showTab(Tab t) {
    w.current = t;
    for (int i = 0; i < TAB_COUNT; ++i) {
        setHidden(w.tabs[i], i != t);
        lv_obj_set_style_bg_color(w.navBtn[i], i == t ? col::accent() : col::panel(), 0);
    }
}

static void buildNav(lv_obj_t* scr) {
    static const char* names[TAB_COUNT] = {LV_SYMBOL_HOME " עבודה", LV_SYMBOL_EYE_OPEN " בדיקות",
                                           LV_SYMBOL_LIST " תוכניות", LV_SYMBOL_IMAGE " דפוסים",
                                           LV_SYMBOL_SETTINGS " הגדרות"};
    lv_obj_t* nav = box(scr, W, NAV_H, col::panel(), 0);
    lv_obj_align(nav, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_pad_all(nav, 8, 0);
    rowFlex(nav, LV_FLEX_ALIGN_CENTER, 8);
    for (int i = 0; i < TAB_COUNT; ++i)
        w.navBtn[i] = button(nav, (W - 16 - 4 * 8) / TAB_COUNT, NAV_H - 16, col::panel(), names[i],
                             &font_he_bold_26, onNav, (void*)(intptr_t)i);
}

// ----------------------------------------------------------------------------- build / refresh
static void uiTimer(lv_timer_t*) {
    app::tick();
    if (app::state().revision != s_rev) refresh();
}

void create() {
    memset(&w, 0, sizeof(w));
    lv_obj_t* scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, col::bg(), 0);
    lv_obj_set_style_base_dir(scr, LV_BASE_DIR_RTL, 0);
    lv_obj_set_style_text_font(scr, &font_he_26, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_base_dir(lv_layer_top(), LV_BASE_DIR_RTL, 0);

    buildHeader(scr);
    void (*builders[TAB_COUNT])(lv_obj_t*) = {buildWork, buildTests, buildPrograms, buildPatterns, buildSettings};
    for (int i = 0; i < TAB_COUNT; ++i) {
        w.tabs[i] = box(scr, W, BODY_H, col::bg(), 0);
        lv_obj_set_pos(w.tabs[i], 0, HEADER_H);
        lv_obj_set_style_pad_all(w.tabs[i], GAP, 0);
        builders[i](w.tabs[i]);
    }
    buildNav(scr);
    buildAlert(scr);
    showTab(TAB_WORK);
    s_progSig = "-";
    s_patSig = "-";
    refresh();
    lv_timer_create(uiTimer, 50, nullptr);
}

void refresh() {
    const hmi::State& st = app::state();
    s_rev = st.revision;
    const bool link = st.linked;

    // header
    lv_obj_set_style_bg_color(w.connDot, link ? col::green() : col::red(), 0);
    lv_label_set_text(w.connText, link ? "מחובר" : "אין קשר לבקר");
    char t[256];
    snprintf(t, sizeof(t), "%s", link ? st.programName() : "");
    lv_label_set_text(w.programText, t);

    lv_color_t pc; const char* ps;
    if (!link)               { pc = col::grey();   ps = "אין קשר"; }
    else if (st.fault)       { pc = col::amber();  ps = LV_SYMBOL_WARNING " תקלה"; }
    else if (st.calibrating) { pc = col::accent(); ps = "קליברציה"; }
    else if (st.active)      { pc = col::green();  ps = LV_SYMBOL_PLAY " פעיל"; }
    else                     { pc = col::red();    ps = LV_SYMBOL_STOP " לא פעיל"; }
    lv_obj_set_style_bg_color(w.statePill, pc, 0);
    lv_label_set_text(w.stateText, ps);

    if (st.admin) {
        // minutes only: LVGL's BIDI reorders "9:59" in right-to-left text
        uint32_t left = (st.admin_until_ms - app::now() + 59999) / 60000;
        snprintf(t, sizeof(t), LV_SYMBOL_CLOSE " מנהל · %u דק'", (unsigned)left);
        lv_label_set_text(w.adminText, t);
        lv_obj_set_style_bg_color(w.adminBtn, col::amber(), 0);
    } else {
        lv_label_set_text(w.adminText, LV_SYMBOL_SETTINGS " מנהל");
        lv_obj_set_style_bg_color(w.adminBtn, col::panel2(), 0);
    }

    // alert
    if (st.alert.level == hmi::AlertLevel::None) {
        setHidden(w.alert, true);
    } else {
        lv_color_t ac = st.alert.level == hmi::AlertLevel::Stop ? col::red()
                      : st.alert.level == hmi::AlertLevel::Warn ? col::amber() : col::accent();
        lv_obj_set_style_bg_color(w.alert, ac, 0);
        const char* icon = st.alert.level == hmi::AlertLevel::Stop ? LV_SYMBOL_STOP "  "
                         : st.alert.level == hmi::AlertLevel::Warn ? LV_SYMBOL_WARNING "  " : "";
        std::string at = std::string(icon) + st.alert.text;
        lv_label_set_text(w.alertText, at.c_str());
        setHidden(w.alert, false);
    }

    // work
    const bool canRun = link && !st.fault && !st.calibrating;
    setEnabled(w.runBtn, canRun);
    lv_obj_set_style_bg_color(w.runBtn, st.active ? col::red() : col::green(), 0);
    lv_label_set_text(w.runText, st.active ? LV_SYMBOL_STOP "  עצור" : LV_SYMBOL_PLAY "  הפעל");
    lv_label_set_text(w.runHint, !link ? "ממתין לחיבור לבקר…"
                                 : st.calibrating ? "מצב קליברציה — הדבק מושבת"
                                 : st.active ? "המכונה פעילה — הדבק יורה לפי הדפוס" : "המכונה לא פעילה");
    snprintf(t, sizeof(t), "%.0f", link ? st.speed_mm_s * 0.06f : 0.0f);
    lv_label_set_text(w.speedValue, link ? t : "—");
    snprintf(t, sizeof(t), "מ' לדקה · %.0f מ\"מ/שנ'", link ? st.speed_mm_s : 0.0f);
    lv_label_set_text(w.speedSub, t);
    snprintf(t, sizeof(t), "%u", (unsigned)st.sheet_count);
    lv_label_set_text(w.sheetsValue, link ? t : "—");
    setEnabled(w.sheetsReset, link);
    lv_obj_set_style_bg_color(w.eyeDot, link && st.eye ? col::eyeOn() : col::grey(), 0);
    lv_label_set_text(w.eyeText, !link ? "—" : st.eye ? "דף" : "אין דף");
    for (int g = 0; g < hmi::NUM_GUNS; ++g) {
        lv_obj_set_style_bg_color(w.gunBox[g], typeColor(st.pattern[g].type), 0);
        lv_label_set_text(w.gunType[g], typeName(st.pattern[g].type));
    }

    // tests
    const bool canTest = link && !st.active && !st.calibrating && !st.fault;
    for (int g = 0; g < hmi::NUM_GUNS; ++g) {
        const auto& p = st.pattern[g];
        setEnabled(w.testBtn[g], canTest && p.type != hmi::PatternType::None);
        if (p.type == hmi::PatternType::Dots) snprintf(t, sizeof(t), "נקודות · %.1f מ\"ש", p.on_timeout_ms);
        else snprintf(t, sizeof(t), "%s", typeName(p.type));
        lv_label_set_text(w.testSub[g], t);
    }
    snprintf(t, sizeof(t), "%s\nמשך בדיקה: %.1f שניות",
             !link ? "אין קשר לבקר" : st.active ? "בדיקת אקדח אפשרית רק כשהמכונה עצורה."
                                       : "לחיצה על אקדח פותחת אותו לבדיקה.",
             st.test_duration_ms / 1000.0);
    lv_label_set_text(w.testNote, t);

    // programs
    lv_label_set_text(w.progCurrent, link ? st.programName() : "—");
    for (auto* b : w.progBtn) setEnabled(b, link);
    fillPrograms();

    fillPatterns();
    fillSettings();
}

} // namespace ui
