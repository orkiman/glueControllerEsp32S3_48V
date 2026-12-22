#!/usr/bin/env python3
"""Collision check of the cabinet model: no printed part may overlap another printed part, a purchased
part or a plug.  Run from the repository root: python3 tools/cabinet/check_collisions.py  (exit code 1 on a hit)."""
import itertools
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "hardware", "cabinet"))
import cabinet as cab  # noqa: E402

MIN_CM3 = 1e-3      # 1 mm3: ignore touching faces

printed = {k: v.val() for k, v in cab.make_parts().items()}
names = (["psu lower", "psu upper", "controller pcb", "devkit", "devkit plugs", "terminals L", "terminals R",
          "din rail", "rail parts"] + [f"m16 {i}" for i in range(6)] + ["mains inlet", "screen glass", "screen pcb"])
dummies = cab.dummies()
assert len(names) == len(dummies), (len(names), len(dummies))
bought = {n: d.val() for n, d in zip(names, dummies)}
usb, pwr = cab.screen_plugs()
bought["screen usb plug"], bought["screen power plug"] = usb.val(), pwr.val()

# parts that are plugged into each other by design
MATED = {("devkit", "devkit plugs"), ("din rail", "rail parts"),
         ("screen glass", "screen pcb"), ("screen pcb", "screen usb plug"), ("screen pcb", "screen power plug")}

hits = 0
pairs = list(itertools.combinations(printed.items(), 2)) + list(itertools.product(printed.items(), bought.items())) \
    + list(itertools.combinations(bought.items(), 2))
for (na, a), (nb, b) in pairs:
    if (na, nb) in MATED:
        continue
    v = a.intersect(b).Volume() / 1000.0
    if v > MIN_CM3:
        hits += 1
        print(f"HIT {na} / {nb}: {v:.3f} cm3")
print(f"{len(pairs)} pairs checked, {hits} hits")

for plug in ("screen usb plug", "screen power plug", "devkit plugs"):
    for other in ("wall_left", "psu upper", "psu lower", "screen pcb"):
        o = printed.get(other) or bought[other]
        print(f"gap {plug} - {other}: {bought[plug].distance(o):.1f} mm")
sys.exit(1 if hits else 0)
