# Cold glue controller (ESP32-S3, 48 V): project memory

This file is read automatically at the start of every Claude session on this
repository. The user works across many separate chat sessions and does not
remember which one holds what, so **everything important must live in this
repo, on `main`.**

## Rules for every session

1. Work on `main`, or merge your branch into `main` before the session ends.
   Do not leave work only on a side branch: that is how ~20 commits (HMI,
   cabinet) sat outside `main` until 2026-12-12.
2. Before ending: update `docs/project_status.md` (detailed, technical) and
   the **Status / Next steps / Session log** sections below (short), then
   push to `main`.
3. Talk to the user in Hebrew. Code, comments and commit messages in English.
4. After every firmware change run `py tools/check_isr_iram.py` on the built
   ELF (ISR code must be IRAM-only; see `docs/project_status.md` section 2).
5. `docs/initial prompt.md` is the original spec: do not edit it. Record
   decisions and deltas in `docs/project_status.md`.

## What the project is

A 4-channel high-speed cold-glue gun controller (up to 330 drops/s) that
replaces an old controller on the machine. ESP32-S3 main controller, LM339
hardware current chopping, DRV8262 drivers, MCP4728 DAC. Operator UI over
newline-delimited JSON (NDJSON).

## Where things are

| Path | What |
|---|---|
| `src/` | ESP32-S3 firmware (PlatformIO). `README.md` has the source tree |
| `gui/` | PC operator GUI (PySide6) over the CP2102 USB-UART |
| `hmi/` | Touch-screen HMI: Elecrow CrowPanel 10.1" ESP32-P4, LVGL 9.1, Hebrew RTL, USB link to the controller. `hmi/README.md` |
| `hardware/` | KiCad board (`coldGlueEsp32HardwareComperator080426`), production files |
| `hardware/cabinet/`, `tools/cabinet/` | 3D-printed cabinet model and generators |
| `docs/project_status.md` | **Detailed living status** of firmware, GUI, decisions |
| `docs/cabinet/` | Cabinet design inputs, wiring diagram, safety, parts/shopping lists, test print |

## Status (short; details in docs/project_status.md)

- **Firmware (stage 1):** code complete, with a real-time safety supervisor.
  Not yet run on the machine (see the bring-up checklist in
  `docs/project_status.md`).
- **PC GUI (stage 2):** feature complete, mock-verified; first run on real
  hardware pending.
- **HMI touch screen:** UI and protocol run in the PC simulator. ESP32-P4
  platform code written but never built or run (ESP-IDF registry unreachable
  from the cloud). First build on the real screen to do.
- **Cabinet:** draft 3 (flat plates in grooves, captive M3 nuts). Fit-test
  plate ready (`docs/cabinet/test-print.md`); waiting for the test print
  results (groove width, inserts, rear-panel parts). Order 1 parts listed.

## Next steps

1. Print the cabinet fit-test plate and report back (groove width that fits,
   anything that did not fit) so the model is updated before the full print.
2. First firmware bring-up on the machine (checklist in
   `docs/project_status.md`).
3. Build and flash the HMI on the CrowPanel with ESP-IDF 5.5 locally.

## Session log

- **Oct-Nov 2026:** firmware, PC GUI and web page developed (see
  `docs/project_status.md` and git log).
- **2026-11-16 to 2026-12-09, session "תכנון ארון חשמל":** cabinet design,
  wiring diagram, shopping lists, HMI on ESP32-P4, USB link to the screen.
  Work was on branch `main-7sf9rm`.
- **2026-12-12:** merged `main-7sf9rm` into `main` (fast-forward), added
  this `CLAUDE.md`.
