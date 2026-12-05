# Cabinet model (draft 3)

`cabinet.py` is a parametric CadQuery model (`pip install cadquery`, then
`python3 cabinet.py`).  It writes STEP and STL files, already in their print
orientation, into `out/` (and SVG previews, not committed).  Edit the
constants at the top of the script and re-run; do not edit the files in
`out/`.  `tools/cabinet/make_viewer.py` regenerates the interactive 3D view
`docs/cabinet/viewer.html`.

Nothing has been printed or test-fitted yet.

## What it is

Table-top box for a standing operator, 280 x 262 x 178 mm, built from flat
plates that are printed lying flat and slot into grooves:

- floor: plate with raised rails forming 4.4 mm grooves (12 mm deep) for
  both side walls, the rear wall and the tilted front panel; all internal
  parts mount on it;
- side walls: on the inside, ribs form channels for the rear wall and the
  front panel;
- rear wall (all sockets) and front panel (touch screen, 15 deg) slide down
  those channels into the floor grooves;
- lid: the floor's mirror image, its grooves take the top edges.

8 screws in total, horizontal from the outside: through the outer rail and
the wall into an M3 x L6 x OD5 heat-set insert in a boss on the inner rail,
so they work in shear.  2 per side wall at the floor, 2 per side wall at
the lid.  The rear wall and the front panel are captured on all four edges
and need no screws.

The model checks that no printed part touches another or a purchased part.
Print the `fit_*` pieces first and tune `CL` (groove clearance).  Details,
masses, settings and assembly: `docs/cabinet/print-order.md`.  Safety and
strength notes: `docs/cabinet/safety.md`.
