# Cabinet model (draft 3)

`cabinet.py` is a parametric CadQuery model (`pip install cadquery`, then
`python3 cabinet.py`).  It writes STEP and STL files, already in their print
orientation, into `out/` (and SVG previews, not committed).  Edit the
constants at the top of the script and re-run; do not edit the files in
`out/`.  `tools/cabinet/make_viewer.py` regenerates the interactive 3D view
`docs/cabinet/viewer.html`.

The test pieces (`fit_*`) are printed and fit; the box itself is not printed yet.

## What it is

Table-top box for a standing operator, 300 x 262 x 178 mm, built from flat
plates that are printed lying flat and slot into grooves:

- floor: plate with raised rails forming 4.2 mm grooves (12 mm deep) for
  both side walls, the rear wall and the tilted front panel; all internal
  parts mount on it;
- side walls: on the inside, ribs form channels for the rear wall and the
  front panel;
- rear wall (all sockets) and front panel (touch screen, 15 deg) slide down
  those channels into the floor grooves; the rear wall has a 4 x 10 mm
  rib inside, 10 mm above the socket bodies, so it does not bow when plugs
  are pushed in or pulled out (it stops short of the mains inlet);
- lid: the floor's mirror image, its grooves take the top edges.

8 screws (M3 x 16) in total, horizontal from the outside: through the outer
rail, the wall and a boss on the inner rail into a captive M3 nut, so they
work in shear.  Floor: the nut drops into a slot from above.  Lid: the nut
slides in from the side so it cannot fall out when the lid is fitted.  (A
heat-set insert there could not be pressed in: its pocket would face the
4.2 mm groove.)  Inserts are used only where they go in from above: board
standoffs, DIN-rail bosses, strap post.  2 per side wall at the floor, 2 per side wall at
the lid.  The rear wall and the front panel are captured on all four edges
and need no screws.

`tools/cabinet/check_collisions.py` checks that no printed part overlaps another
or a purchased part, including envelopes for straight USB-C plugs in the DevKit (its connectors
face the front of the cabinet: about 25 mm free in front of the plugs before
the back of the screen) and for the two plugs in the screen's side edge (board
V1.3: left as seen from the front, 18 mm free up to the side wall - a
right-angle USB-C plug in "USB2.0", and the XH power plug in "UART3-IN").
Print the `fit_*` pieces first and tune `CL` (groove clearance, 0.1 per
side now) with the `fit_grooves` gauge (4.1 / 4.2 / 4.3 / 4.4 mm).  Details,
masses, settings and assembly: `docs/cabinet/print-order.md`.  Safety and
strength notes: `docs/cabinet/safety.md`.
