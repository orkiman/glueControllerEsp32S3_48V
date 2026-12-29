# Shopping list (draft 1)

Links were found by web search on 2026-11-16.  Price, stock and shipping to
Israel were NOT checked: open each link and confirm before ordering.  The
search snippets showed the Lumberg sockets as out of stock at TME at some
point, so check stock first; the binder parts are the equivalent.

Most items are from one distributor (TME, Poland, ships to Israel) to pay
shipping once.  Generic parts are cheaper on AliExpress.

## A. One order at TME

| # | Item | Qty | Part | Link |
| - | ---- | --- | ---- | ---- |
| 1 | Gun socket, M16 5-pole 240 deg, female, panel | 4 (+1 spare) | Lumberg 0304 05-1 | https://www.tme.eu/en/details/0304-05-1/m16-connectors/lumberg/0304-05-1/ |
| 2 | Encoder socket, M16 5-pole 180 deg, female, panel | 1 | Lumberg 0304 05 | https://www.tme.eu/en/details/0304-05/m16-connectors/lumberg/0304-05/ |
| 3 | Eye socket, M16 3-pole, female, panel | 1 | Lumberg 0304 03 | https://www.tme.eu/en/details/0304-03/m16-connectors/lumberg/0304-03/ |
| 4 | Power supply 24 V 4.5 A | 2 | Mean Well LRS-100-24 | https://www.tme.eu/en/details/lrs-100-24/built-in-power-supplies/mean-well/ |
| 5 | Mains inlet C14, switch, fuse 5x20, filter, snap-in | 1 | Schaffner FN370-2-21 | https://www.tme.eu/html/EN/socket-ac-supply-c14-e-schaffner-te-connectivity/ramka_35117_EN_pelny.html |
| 6 | USB panel feed-through, D type | 1 | Neutrik NAUSB-W | https://www.tme.eu/en/details/ntr-nausbw/usb-ieee1394-connectors/neutrik/nausb-w/ |
| 7 | DIN rail parts: see the table below | | | search at the distributor |
| 8 | Fuses 5x20 slow: 2 A, 4 A, 1 A, 0.5 A | 3 each | any | https://www.tme.eu/en/katalog/fuseholders_100088/ (fuses are in the neighbouring category) |
| 9 | Diode 6 A, >= 100 V, axial | 2 (+2) | 6A10 | search "6A10" at TME |
| 10 | Resistor 1.5 k, 1 W (or 2 W), axial | 1 (+2) | any | search at TME |

DIN rail parts (replace the on-cable fuse holders and the lever connectors):

| Item | Qty | Notes |
| ---- | --- | ----- |
| DIN rail 35 x 7.5 mm, perforated, 155 mm | 1 | cut from a longer piece |
| Fuse terminal for 5x20 fuses, DIN rail | 4 | e.g. Phoenix Contact UT 4-HESI (5x20) - part name from memory, verify |
| Feed-through terminal 2.5 mm2, DIN rail | 10 | 4 for 0 V, 3 for +24 V sensors, 2 for the encoder resistor, 1 spare; e.g. Phoenix UT 2,5 or Wago 2002 |
| Push-in jumper bars for those terminals | 2-3 | to join the 0 V group and the +24 V group |
| PE terminal, DIN rail | 1 | |
| End stops for DIN rail | 2 | |

If the Lumberg sockets are out of stock: binder 09-0320-00-05 (gun),
09-0316-00-05 (encoder), 09-0308-00-03 (eye).

All M16 lines exist in front-mount and rear-mount versions.  Either works;
the hole in the box is set to the one that arrives.

## B. Order 2 - screen and generic parts (Mouser order 1 placed 2026-11-24)

| Item | Qty | Notes |
| ---- | --- | ----- |
| Elecrow CrowPanel Advanced 10.1 (ESP32-P4), without camera | 1 | Elecrow cart, DDP Economy Express |
| M3 brass heat-set inserts, length 5-6 mm | 50 | Bought (M3 x L6 x OD5); 7 used in draft 3 |
| M3 screws, stainless, hex socket, 6-16 mm assortment, with washers | 1 kit | Lid, front panel, board, rail, strap |
| Thread-forming screws for plastic, M3 x 8 (or 2.9 x 8) | 4 | Screen PCB into the panel standoffs |
| M3 hex nuts + M3 x 16 pan-head screws | 8 + 8 (and spares) | Cabinet wall joints (draft 3): screw from the outside into a captive nut.  Often in the M3 screw kit |
| Mains wire H05V-K 0.75 mm2: brown, blue, green-yellow | 1 m each | Inlet to the two supplies |
| Wire 0.75 mm2 red and black (or blue) | 2 m each | 24 V / 48 V |
| Wire 0.5 mm2, two or three colours | 3 m each | Guns, eye, encoder (the M16 solder cups take max 0.5 mm2) |
| Ferrules 0.5 / 0.75 mm2 assortment, and a crimper if you have none | 1 kit | |
| Heat-shrink sleeve assortment | 1 kit | Solder cups, diode and resistor legs |
| Cable ties and stick-on tie mounts | 1 pack | Keep mains wires apart from the rest |
| USB-A male to USB-C data cable, 40-50 cm (USB-C end straight or right-angle) | 1 | DevKit "UART" port (USB-C) to the inside (USB-A) of the rear USB feed-through.  Data cable, not charge-only |
| JST XH 2.54 4-pin cable, pre-crimped, 50 cm | 1 (+ 1 spare) | Screen UART3-IN (power only: GND and VCC) to the DDR-30G-5 on the rail.  Shorter ones, such as the one supplied with the screen, need an extension |
| USB-C to USB-C data cable, 50 cm, one end right-angle, preferably thin and flexible | 1 | Screen "USB2.0" port (right-angle end) to the DevKit's native "USB" port (straight end).  Both right-angle types fit: "left/right" with the cable pointing UP along the screen edge (pointing down it hits the UART3-IN plug), or "up/down" with the cable towards the rear.  The head may stick out at most 15 mm from the screen's port.  USB 2.0 data is enough; a 100 W / USB4 cable is thick and stiff.  The owner's 30 cm cable is too short for the box (good for bench tests) |
| USB A-B cable ("printer cable") | 1 | PC to the box, if you have none |
| 10.1 inch screen protector film | 1 | Cut to size; replace when glue gets on it |
| Rubber feet, stick-on | 4 | |
| "230 V - unplug before opening" label | 1 | Rear panel |
| Filament: ASA or ABS (better: a UL94 V-0 flame-retardant grade) | 2 kg | Box is up to about 1.5 kg |

## C. Later (touch-screen stage)

24 V to 5 V converter, 3 A, and the screen itself.

## After the parts arrive

Measure and update in `hardware/cabinet/cabinet.py`: `M16_HOLE_D`, `IEC_W`,
`IEC_H`, and the insert pocket `INSERT_D`.
