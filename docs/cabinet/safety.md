# Cabinet - electrical safety and strength notes

Not a certification; a list of what the design does and what to keep when
building it.

## Electrical

- Mains stays at the rear-left corner: inlet (switch + 2 A T fuse) to the
  two supply inputs only.  Short wires, H05V-K 0.75 mm2, ferrules, tied
  down and routed away from the low-voltage wiring.
- Protective earth: inlet PE to the FG terminal of both supplies.
- 0 V bonded to PE at one point (PELV).  The PC's USB already ties 0 V to
  the PC's earth, so this only makes it deliberate.  The upper supply then
  sits at +24 V above earth, which is normal for a series stack.
- 24 V and 48 V are below 60 V DC (SELV/PELV range).
- Lid and front panel need a tool to open.  Label: "230 V - unplug before
  opening".  Unplug the mains cord before opening.
- A printed cover over the supplies' mains terminals is worth adding.
- The M16 socket shells and the USB feed-through touch only low voltage.
- Fuses: 2 A T mains, F1-F4 on the DC side (see the wiring diagram).

## Material and fire

- Not PLA (soft at 55-60 C, burns easily).
- ASA or ABS: good up to about 90 C, tough.  The H2C's closed chamber
  prints them without warping.
- Better for a box with mains inside: a filament rated UL94 V-0
  (flame retardant).
- The supplies have their own metal case and the inlet is fused, so the
  printed box is not the only fire barrier.

## Strength

- Every wall is a flat 4 mm plate printed lying flat: the layers run along
  the plate, so pushing on a wall (e.g. plugging a cable into the rear
  wall) loads the strong direction, not the layer bonds.
- Plates sit in 12 mm deep grooves on all captured edges; the rear wall and
  front panel act as shear panels, so no diagonal braces are needed.
- The 8 joint screws are horizontal and work in shear: outer rail, wall,
  9 x 12 mm boss on the inner rail, captive M3 nut.
- The rear wall has a horizontal rib (4 x 10 mm) above the M16 sockets,
  10 mm clear of the socket bodies and nuts, against bowing when plugs are
  pushed in or pulled out.
- Wall thinned to 3 mm only around the mains inlet.
- Print with 4-5 walls, 25-30 % gyroid infill, 5 top and bottom layers:
  the plates come out practically solid.
- The screen glass sits 4 mm behind the front panel's lip.
