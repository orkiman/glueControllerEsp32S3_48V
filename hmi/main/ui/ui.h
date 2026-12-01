#pragma once
// =============================================================================
// Touch-screen UI (LVGL 9.1, 1024 x 600, Hebrew, right-to-left).
// Reads app::state(), sends commands through app::send().
// =============================================================================

namespace ui {

enum Tab { TAB_WORK = 0, TAB_TESTS, TAB_PROGRAMS, TAB_PATTERNS, TAB_SETTINGS, TAB_COUNT };

void create();          // build all screens on the active display
void refresh();         // redraw from app::state() (called by the UI timer when it changes)

// For the simulator and tests
void showTab(Tab t);
void openAdminPrompt();
void closeModal();
void openPatternEditor(int gun);           // 0-based, -1 = back to the overview
void editSetting(int id);                 // settings row index, opens its editor
void editPatternValue(int segment, int field);   // field 0 start, 1 end, 2 spacing
void programSaveAs();
void programNew();
void programRename();
void programDelete();

} // namespace ui
