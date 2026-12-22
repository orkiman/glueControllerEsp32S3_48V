# Cabinet fit-test print

Files: `hardware/cabinet/out/test_print/`
- `cabinet_test_print.3mf` - all pieces laid out on one plate (220 x 176 mm),
  each already in its print orientation; open it directly in Bambu Studio.
- one STL per piece, if you prefer to place them yourself.
Regenerate with `python3 tools/cabinet/make_test_plate.py`.

Print in the cabinet's material (ASA / ABS) with the cabinet's settings
(4-5 walls, 25-30 % gyroid, 5 top / bottom layers, 0.2 mm layers), and
elephant-foot compensation on.  About 75 cm3 of plastic.

| Piece | What to check | You need |
| ----- | ------------- | -------- |
| `fit_grooves` | Push `fit_wall` into the 4.1 / 4.2 / 4.3 / 4.4 mm grooves. Pick the one where it slides in by hand all the way down without play | `fit_wall` |
| `fit_rail` + `fit_wall` | The wall piece in the groove; an M3 nut drops into the slot from above and lines up with the hole; an M3 x 16 screw from the outside through rail, wall and boss into the nut; tighten - the wall must be clamped firmly | 1 x M3 nut, 1 x M3 x 16 |
| `fit_insert` | Press one M3 x L6 x OD5 insert in with the soldering iron; it should sit flush and straight, a screw should go in without force | 1 insert, M3 screw |
| `fit_rear` | One Amphenol M16 socket (hole + key slot, tighten its rear nut - is there room under the rib?), the Bulgin inlet snaps in (wall 3 mm there), the Neutrik USB feed-through and its 2 screws | the parts from Mouser |

Report back: the groove width that fits, and anything that did not fit
(with a measurement or a photo).  The cabinet model is then updated before
the full print.

## Round 1 results (2026-12-21) and round 2

- Groove gauge: the 4.2 mm groove is right (snug, no play) -> `CL` = 0.1
  stays as modelled.
- Nut slot + screw, heat-set insert in the standoff, rear-wall rib
  clearance: all fine.
- M16 socket (EYE): fits.
- Neutrik USB feed-through: the two flange screw holes were mirrored, so it
  only fitted from behind.  Fixed: seen from outside they are now top-left
  and bottom-right (`USB_SCREWS`).
- Bulgin mains inlet: at a 3.0 mm wall the snap latches caught on one corner
  only.  Wall around the inlet thinned to 2.5 mm (`IEC_PANEL_T`).

Round 2 re-tests only these two: `cabinet_test_print_round2.3mf`, one
piece of rear wall with the inlet and the USB cut-outs (51 x 143 x 4 mm,
about 17 cm3).  Picture as seen from outside: `test-round2-inlet-usb.png`.

Round 2 result (2026-12-22): mains inlet (2.5 mm wall) and USB feed-through (corrected screw holes) both fit.  Rear wall ready to print.
