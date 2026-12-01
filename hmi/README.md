# Touch-screen HMI (Elecrow CrowPanel Advanced 10.1, ESP32-P4)

Operator interface that runs on the touch screen in the cabinet's front
panel and talks to the controller over USB (screen = USB host, controller =
CDC device on the DevKit's native USB port; see
`docs/project_status.md` section 7.1f).  Same NDJSON protocol as the PC GUI.

Status: UI and protocol layer written and running in the PC simulator.
The ESP32-P4 platform part (display EK79007 over MIPI-DSI, touch GT911,
USB host CDC-ACM, LVGL port) is not written yet.  Nothing has run on the
screen.

## Layout

```
hmi/
  main/app/hmi_state.h   everything the screen knows about the controller
  main/app/protocol.*    parse controller events, build commands (ArduinoJson)
  main/app/app.*         link glue: ping every 500 ms, get_state on connect, admin mode
  main/ui/ui.*           LVGL 9.1 screens, 1024 x 600, Hebrew right-to-left
  main/ui/fonts/         generated LVGL fonts (do not edit; see fonts/)
  fonts/                 Noto Sans Hebrew + icon font, make_fonts.sh
  sim/                   PC simulator: headless display, scripted controller, screenshots
```

`main/app` and `main/ui` have no platform code; the same files build for
the screen and for the simulator.

## Screens

Header: connection, active program, machine state, admin button.
Tabs: work (start/stop, speed, sheet counter, eye, guns), gun tests,
programs (load), patterns, settings.  Alerts (safety trips, calibration,
rejected values) use the same texts as the PC GUI.  Admin mode: password
1234, 10 minutes, as on the PC.

Editing (admin; a tap without admin asks for the password):
- Settings: tap a row, numeric keypad with the PC GUI's ranges (pick
  0.1-1.5 A > hold 0.05-0.5 A, ...), choice dialogs for encoder source and
  eye logic, test duration (screen-local), encoder calibration (arm /
  cancel).  Sent at once as `set_config` with that one field.
- Patterns: tap a gun to open its editor: type (none / lines / dots), drop
  size, one row per segment (start / end / spacing, delete), add, clear.
  Checked before sending (end >= start, spacing > 0, no overlap, <= 64)
  and sent at once as a full `set_pattern`, like the PC editor.
- The screen updates its own copy at once; if the controller rejects a
  value it re-sends the old one (see 7.1f) and the screen shows why.

- Programs: save as (asks before overwriting a name), new (empty
  patterns, current settings, like the PC GUI), rename, delete (not the
  last one).  On-screen keyboard: Hebrew in the physical Israeli layout,
  digits / signs, Latin.  Names are limited to the controller's 31 bytes
  (about 15 Hebrew letters) without cutting a letter.

Still to do: the ESP32-P4 platform port.

## Simulator

```
cd hmi/sim && ./build.sh        # Linux: g++, git, python3 + Pillow
```

Fetches LVGL 9.1.0 and ArduinoJson 7.2.1 into `sim/.deps`, builds, runs the
scripted scenes in `sim_main.cpp` and writes PNGs to `sim/out/`.  Copies of
the current screenshots are in `docs/hmi/`.

LVGL note: in 9.1 a right-to-left flex row with free space is drawn shifted
by that free space; centred rows are therefore sized to their content.
