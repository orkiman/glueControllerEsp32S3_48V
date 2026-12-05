#!/usr/bin/env python3
"""Builds docs/cabinet/viewer.html: an interactive 3D view of the cabinet model.

Run from the repository root:  python3 tools/cabinet/make_viewer.py
Needs CadQuery.  Parts are tessellated coarsely and embedded as base64
binary STL; the page uses three.js from jsDelivr.  Also prints volume and
mass per printed part (for docs/cabinet/print-order.md).
"""
import base64
import io
import json
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "hardware", "cabinet"))
import cabinet as cab  # noqa: E402
import cadquery as cq  # noqa: E402

TOL, ANG = 0.25, 0.4


def stl_b64(wp):
    shape = wp.val() if hasattr(wp, "val") else wp
    if hasattr(wp, "vals") and len(wp.vals()) > 1:
        shape = cq.Compound.makeCompound(wp.vals())
    verts, tris = shape.tessellate(TOL, ANG)
    buf = io.BytesIO()
    buf.write(b"\0" * 80)
    buf.write(struct.pack("<I", len(tris)))
    for t in tris:
        a, b, c = (verts[i] for i in t)
        buf.write(struct.pack("<3f", 0, 0, 0))
        for v in (a, b, c):
            buf.write(struct.pack("<3f", v.x, v.y, v.z))
        buf.write(b"\0\0")
    return base64.b64encode(buf.getvalue()).decode()


def compound(items):
    return cq.Workplane("XY").add(cq.Compound.makeCompound([i.val() for i in items]))


def main():
    P = cab.make_parts()
    d = cab.dummies()
    n = cab.N_IN * -1          # front panel outward normal
    parts = [
        # id, Hebrew name, group, colour, opacity, mesh, explode offset (x, y, z)
        ("floor", "רצפה עם מסילות", "printed", "#7d8a96", 1.0, P["floor"], (0, 0, -30)),
        ("wall_l", "דופן שמאל", "printed", "#8996a1", 1.0, P["wall_left"], (-70, 0, 0)),
        ("wall_r", "דופן ימין", "printed", "#8996a1", 1.0, P["wall_right"], (70, 0, 0)),
        ("rear", "דופן אחורית עם השקעים", "printed", "#6f7c88", 1.0, P["rear_wall"], (0, 70, 0)),
        ("lid", "מכסה עליון", "printed", "#8f9ba6", 1.0, P["lid"], (0, 0, 90)),
        ("strap", "פס הידוק ספקים", "printed", "#b0793a", 1.0, P["psu_strap"], (0, 0, 40)),
        ("spacer", "מסגרת בין הספקים", "printed", "#b0793a", 1.0, P["psu_spacer"], (0, 0, 20)),
        ("panel", "פנל קדמי (מודפס)", "panel", "#5f6f7f", 1.0, P["front_panel"], (0, n.y * 70, n.z * 70)),
        ("psu", "2 ספקי Mean Well LRS-100-24", "parts", "#c9ced3", 0.55, compound(d[0:2]), (0, 0, 0)),
        ("pcb", "כרטיס הבקרה + ESP32", "parts", "#2f9e5a", 0.6, compound([d[2], d[3], d[5], d[6]]), (0, 0, 0)),
        ("usb", "תקעי USB (ESP32 ומסך)", "parts", "#e07b39", 0.6, compound([d[4], cab.screen_usb_plug()]), (0, 0, 0)),
        ("din", "פס DIN, נתיכים ומהדקים", "parts", "#d9a441", 0.45, compound(d[7:9]), (0, 0, 0)),
        ("m16", "6 שקעי M16", "parts", "#cfd5da", 0.7, compound(d[9:15]), (0, 70, 0)),
        ("iec", "שקע חשמל Bulgin", "parts", "#33363a", 0.7, d[15], (0, 70, 0)),
        ("screen", "מסך CrowPanel 10.1", "panel", "#1c3d6e", 0.75, compound(d[16:18]), (0, n.y * 70, n.z * 70)),
    ]
    data = []
    for pid, name, group, color, op, wp, ex in parts:
        data.append({"id": pid, "name": name, "group": group, "color": color, "opacity": op,
                     "explode": list(ex), "stl": stl_b64(wp)})
        print(pid, round(len(data[-1]["stl"]) / 1024), "kB")

    # volumes / masses of the printed parts (ASA ~1.07 g/cm3, solid)
    for name, wp in P.items():
        v = wp.val().Volume() / 1000.0
        print(f"VOL {name}: {v:.0f} cm3, ~{v * 1.07:.0f} g solid")

    tpl = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "viewer_template.html")).read()
    bb = cq.Compound.makeCompound([P[k].val() for k in ("floor", "wall_left", "wall_right", "rear_wall", "front_panel", "lid")]).BoundingBox()
    meta = {"W": round(bb.xlen, 1), "D": round(bb.ylen, 1), "H": round(bb.zlen, 1), "tilt": cab.TILT}
    html = tpl.replace("/*__PARTS__*/[]", json.dumps(data)).replace("/*__META__*/{}", json.dumps(meta))
    out = os.path.join(ROOT, "docs", "cabinet", "viewer.html")
    open(out, "w").write(html)
    print("wrote", out, round(len(html) / 1024 / 1024, 2), "MB")


if __name__ == "__main__":
    main()
