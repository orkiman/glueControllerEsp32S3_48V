#include "ui.h"

#include <stdio.h>
#include <string.h>
#include <string>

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

    // patterns
    lv_obj_t* lane[hmi::NUM_GUNS];
    lv_obj_t* laneTitle[hmi::NUM_GUNS];
    lv_obj_t* patScale;

    // settings
    lv_obj_t* setValue[9];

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
    if (w.modal) lv_obj_delete(w.modal);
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
    button(row, 230, 80, col::grey(), "ביטול", &font_he_bold_26, onModalCancel, nullptr);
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

    w.adminBtn = button(w.header, 150, 54, col::panel2(), LV_SYMBOL_SETTINGS " מנהל", &font_he_20,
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
    lv_obj_t* note = label(side, &font_he_20, col::muted(),
                           "לחיצה על תוכנית ברשימה טוענת אותה.\n"
                           "שמירה בשם, שינוי שם ומחיקה — במצב מנהל (בשלב הבא).");
    lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(note, lv_pct(100));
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

// ----------------------------------------------------------------------------- patterns tab (view)
static constexpr int LANE_W = W - 2 * GAP - 190 - 36;

static void buildPatterns(lv_obj_t* tab) {
    colFlex(tab, LV_FLEX_ALIGN_START, 10);
    for (int g = 0; g < hmi::NUM_GUNS; ++g) {
        lv_obj_t* row = box(tab, W - 2 * GAP, 82, col::panel());
        lv_obj_set_style_pad_hor(row, 14, 0);
        rowFlex(row, LV_FLEX_ALIGN_START, 18);
        w.laneTitle[g] = label(row, &font_he_bold_26, col::text(), "");
        lv_obj_set_width(w.laneTitle[g], 170);
        w.lane[g] = box(row, LANE_W, 44, col::panel2(), 6);
        lv_obj_set_style_base_dir(w.lane[g], LV_BASE_DIR_LTR, 0);   // 0 mm on the left, like the PC editor
    }
    w.patScale = label(tab, &font_he_20, col::muted(), "");
    lv_obj_set_width(w.patScale, W - 2 * GAP);
    lv_obj_set_style_text_align(w.patScale, LV_TEXT_ALIGN_CENTER, 0);
}

static void fillPatterns() {
    const auto& st = app::state();
    std::string sig;
    for (const auto& p : st.pattern) {
        sig += std::to_string((int)p.type) + ";";
        for (const auto& e : p.elements)
            sig += std::to_string(e.start_mm) + "," + std::to_string(e.end_mm) + "," + std::to_string(e.spacing_mm) + ";";
    }
    if (sig == s_patSig) return;
    s_patSig = sig;
    float maxMm = 100;
    for (const auto& p : st.pattern)
        for (const auto& e : p.elements) if (e.end_mm > maxMm) maxMm = e.end_mm;
    maxMm *= 1.1f;
    for (int g = 0; g < hmi::NUM_GUNS; ++g) {
        const auto& p = st.pattern[g];
        char t[48];
        snprintf(t, sizeof(t), "%d · %s", g + 1, typeName(p.type));
        lv_label_set_text(w.laneTitle[g], t);
        lv_obj_clean(w.lane[g]);
        if (p.type == hmi::PatternType::None) continue;
        for (const auto& e : p.elements) {
            int x0 = (int)(e.start_mm / maxMm * LANE_W), x1 = (int)(e.end_mm / maxMm * LANE_W);
            if (p.type == hmi::PatternType::Lines) {
                lv_obj_t* seg = box(w.lane[g], LV_MAX(x1 - x0, 3), 28, col::lines(), 4);
                lv_obj_set_pos(seg, x0, 8);
            } else {
                float step = e.spacing_mm > 0 ? e.spacing_mm : 5;
                int n = 0;
                for (float mm = e.start_mm; mm <= e.end_mm + 0.01f && n < 400; mm += step, ++n) {
                    lv_obj_t* d = box(w.lane[g], 6, 6, col::dots(), LV_RADIUS_CIRCLE);
                    lv_obj_set_pos(d, (int)(mm / maxMm * LANE_W) - 3, 19);
                }
            }
        }
    }
    char s[256];
    snprintf(s, sizeof(s), "סרגל: 0 עד %.0f מ\"מ מתחילת הדף (משמאל לימין) · צפייה בלבד — עריכה בשלב הבא", maxMm);
    lv_label_set_text(w.patScale, s);
}

// ----------------------------------------------------------------------------- settings tab (view)
static const char* const kSetNames[9] = {
    "פולסים למ\"מ", "מהירות מינימום (מ\"מ/שנ')", "היסט עין (מ\"מ)", "סינון עין (מ\"ש)",
    "זרם משיכה (A)", "זרם החזקה (A)", "מקור אנקודר", "היפוך עין", "אורך דף לקליברציה (מ\"מ)"};

static void buildSettings(lv_obj_t* tab) {
    lv_obj_set_flex_flow(tab, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_column(tab, GAP, 0);
    lv_obj_set_style_pad_row(tab, 10, 0);
    const int cw = (W - 3 * GAP) / 2;
    for (int i = 0; i < 9; ++i) {
        lv_obj_t* r = box(tab, cw, 66, col::panel());
        lv_obj_set_style_pad_hor(r, 16, 0);
        rowFlex(r, LV_FLEX_ALIGN_SPACE_BETWEEN, 10);
        label(r, &font_he_20, col::muted(), kSetNames[i]);
        w.setValue[i] = label(r, &font_he_bold_26, col::text(), "");
    }
    lv_obj_t* note = label(tab, &font_he_20, col::muted(), "שינוי הגדרות — במצב מנהל (בשלב הבא).");
    lv_obj_set_width(note, W - 2 * GAP);
}

static void fillSettings() {
    const auto& c = app::state().config;
    char b[32];
    auto set = [&](int i, const char* fmt, double v) { snprintf(b, sizeof(b), fmt, v); lv_label_set_text(w.setValue[i], b); };
    set(0, "%.4f", c.pulses_per_mm);
    set(1, "%.0f", c.min_speed_mm_s);
    set(2, "%.1f", c.photocell_offset_mm);
    set(3, "%.0f", c.debounce_ms);
    set(4, "%.2f", c.pick_current_a);
    set(5, "%.2f", c.hold_current_a);
    lv_label_set_text(w.setValue[6], c.encoder_source ? "כניסת 24V" : "כניסה מהירה");
    lv_label_set_text(w.setValue[7], c.photocell_invert ? "כן" : "לא");
    set(8, "%.0f", c.calib_paper_mm);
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
        uint32_t left = (st.admin_until_ms - app::now()) / 1000;
        snprintf(t, sizeof(t), LV_SYMBOL_CLOSE " מנהל %u:%02u", (unsigned)(left / 60), (unsigned)(left % 60));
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
    fillPrograms();

    fillPatterns();
    fillSettings();
}

} // namespace ui
