#!/usr/bin/env python3
"""Build the fit-test print: one 3MF plate with all test pieces laid out for the
Bambu H2C, plus one STL per piece.

Run from the repository root:
    python3 tools/cabinet/make_test_plate.py          # round 1: all fit-test pieces
    python3 tools/cabinet/make_test_plate.py round2   # round 2: mains inlet + USB only
Output: hardware/cabinet/out/test_print/
"""
import os
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "hardware", "cabinet"))
import cabinet as cab  # noqa: E402
from cadquery import exporters  # noqa: E402

OUT = os.path.join(ROOT, "hardware", "cabinet", "out", "test_print")

# (name, position of the piece's lower-left corner on the plate, mm).  Plate origin = bed corner.
LAYOUTS = {}
LAYOUT = [
    ("fit_rear", (40, 40)),      # rear-wall section: M16 hole, mains inlet, USB, part of the rib
    ("fit_grooves", (150, 40)),  # groove gauge 4.1 / 4.2 / 4.3 / 4.4 mm
    ("fit_rail", (150, 85)),     # floor groove + nut boss
    ("fit_wall", (185, 85)),     # matching wall piece with the screw hole
    ("fit_insert", (150, 140)),  # board standoff with an insert pocket
]
LAYOUTS["round1"] = ("cabinet_test_print.3mf", LAYOUT)
# round 2 (after the first test): mains inlet wall 2.5 mm, USB flange screws mirrored
LAYOUTS["round2"] = ("cabinet_test_print_round2.3mf", [("fit_inlet_usb", (60, 60))])


def mesh(shape):
    """Closed triangle mesh: the tessellation repeats vertices along face edges, so merge them."""
    verts, tris = shape.val().tessellate(0.02, 0.2)
    index, out_v, remap = {}, [], []
    for v in verts:
        key = (round(v.x, 4), round(v.y, 4), round(v.z, 4))
        if key not in index:
            index[key] = len(out_v)
            out_v.append(key)
        remap.append(index[key])
    out_t = []
    for a, b, c in tris:
        a, b, c = remap[a], remap[b], remap[c]
        if a != b and b != c and a != c:
            out_t.append((a, b, c))
    return out_v, out_t


def write_3mf(path, objects):
    """Minimal 3MF: one mesh object per piece, placed on the build plate."""
    model = ['<?xml version="1.0" encoding="UTF-8"?>',
             '<model unit="millimeter" xml:lang="en-US" '
             'xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">',
             '<resources>']
    for i, (name, (verts, tris), _) in enumerate(objects, start=1):
        model.append(f'<object id="{i}" name="{name}" type="model"><mesh><vertices>')
        model.extend(f'<vertex x="{x:.4f}" y="{y:.4f}" z="{z:.4f}"/>' for x, y, z in verts)
        model.append('</vertices><triangles>')
        model.extend(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>' for a, b, c in tris)
        model.append('</triangles></mesh></object>')
    model.append('</resources><build>')
    for i, (_, _, (tx, ty)) in enumerate(objects, start=1):
        model.append(f'<item objectid="{i}" transform="1 0 0 0 1 0 0 0 1 {tx} {ty} 0"/>')
    model.append('</build></model>')
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("[Content_Types].xml",
                   '<?xml version="1.0" encoding="UTF-8"?><Types xmlns="http://schemas.openxmlformats.org/'
                   'package/2006/content-types"><Default Extension="rels" ContentType="application/'
                   'vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" '
                   'ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>')
        z.writestr("_rels/.rels",
                   '<?xml version="1.0" encoding="UTF-8"?><Relationships xmlns="http://schemas.openxmlformats.org/'
                   'package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel0" '
                   'Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')
        z.writestr("3D/3dmodel.model", "\n".join(model))


def main():
    os.makedirs(OUT, exist_ok=True)
    fname, layout = LAYOUTS[sys.argv[1] if len(sys.argv) > 1 else "round1"]
    tests = cab.make_fit_tests(cab.make_parts())
    objects, placed = [], []
    for name, pos in layout:
        flat = cab.lay_flat(name, tests[name])
        exporters.export(flat, os.path.join(OUT, f"{name}.stl"), tolerance=0.02, angularTolerance=0.2)
        bb = flat.val().BoundingBox()
        print(f"{name:12s} {bb.xlen:6.1f} x {bb.ylen:6.1f} x {bb.zlen:5.1f} mm  at {pos}")
        objects.append((name, mesh(flat), pos))
        placed.append((pos[0], pos[1], pos[0] + bb.xlen, pos[1] + bb.ylen))
    # pieces must not overlap on the plate
    for i in range(len(placed)):
        for j in range(i + 1, len(placed)):
            a, b = placed[i], placed[j]
            assert a[2] <= b[0] or b[2] <= a[0] or a[3] <= b[1] or b[3] <= a[1], (layout[i][0], layout[j][0])
    write_3mf(os.path.join(OUT, fname), objects)
    print("plate extent", max(p[2] for p in placed), "x", max(p[3] for p in placed), "mm")
    print("wrote", OUT)


if __name__ == "__main__":
    main()
