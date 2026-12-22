#!/usr/bin/env python3
"""Parametric model of the controller cabinet (CadQuery).  DRAFT 3.

Run:  python3 cabinet.py      -> writes STEP / STL into ./out (and SVG previews)

Table-top box for a standing operator, built from flat plates that are each
printed lying flat (strongest direction, accurate holes, smooth outside):

  floor       plate with raised rails: grooves for both side walls, the rear
              wall and the front panel; the internal parts sit on it
  side walls  flat plates; on the inside, ribs form channels for the rear
              wall and the (15 deg tilted) front panel
  rear wall   slides down into the side-wall channels and the floor groove;
              carries all the sockets
  front panel with the touch screen; slides down the tilted channels
  lid         plate with rails underneath, the floor's mirror image

Only 8 screws (M3 x 16), all horizontal from the outside: through the outer
rail, through the wall, through a boss on the inner rail into a captive M3
nut - so the screws work in shear.  Floor bosses: the nut drops into a slot
from above.  Lid bosses (the lid is upside down while printing and right
way up when fitted): the nut slides in from the side, so it cannot fall
out.  2 per side wall into the floor, 2 per side wall into
the lid.  The rear wall and front panel need no screws: they are captured on
all four edges.  Service: 4 lid screws out, lid off, then the rear wall or
the front panel lifts straight out.

Axes: x = width (left to right seen from the front), y = depth (front to
rear), z = up.  y = 0 is the front edge of the floor.  All sizes in mm.
Constants marked VERIFY are taken from datasheets or the maker's 3D model but
not yet checked on the real part.  Groove fit depends on the printer: print
the fit_* test pieces first and adjust CL.
"""
import math
import os
import cadquery as cq
from cadquery import exporters

# ------------------------------------------------------------------ plates and grooves
W, D = 300.0, 262.0         # floor footprint (fits the Bambu H2C: 330 x 320); 280 -> 300 on 2026-12-22 to
                            # make room for the USB-C plug in the side edge of the V1.3 screen board
WT = 4.0                    # every wall / panel plate
CL = 0.1                    # clearance per side in a groove -> groove width 4.2 (tune with fit_grooves)
GW = WT + 2 * CL
RW = 3.0                    # rail and rib thickness
GD = 12.0                   # floor / lid groove depth
CH = 8.0                    # side-wall channel depth for the rear wall and the front panel
FT, LT = 4.0, 4.0           # floor and lid plate thickness
ZL = 174.0                  # underside of the lid plate -> overall height ZL + LT = 178
TILT = 15.0                 # front panel leans back from vertical
A = math.radians(TILT)
TAN, COS = math.tan(A), math.cos(A)

XO0, XO1 = RW + CL, W - RW - CL             # side walls' outer faces
XI0, XI1 = XO0 + WT, XO1 - WT               # side walls' inner faces (7.1 / 292.9)
YR1 = D - RW - CL                           # rear wall outer face
YR0 = YR1 - WT                              # rear wall inner face
Z_WALL_TOP = ZL - CL
Z_RIB0, Z_RIB1 = FT + GD + CL, ZL - GD - CL  # side-wall ribs stay clear of the floor / lid rails

# M3 x L6 x OD5 heat-set inserts (bought): vertical pockets, pressed in from above
INSERT_D, INSERT_DEPTH = 4.4, 7.0
SCREW_D, WALL_HOLE_D = 3.4, 3.6
# wall joints: captive M3 hex nuts (5.5 across flats, 6.35 across corners, 2.4 thick)
BOSS_L, BOSS_W = 9.0, 12.0                  # boss on the inner rail: depth into the box, length
NUT_AF, NUT_AC, NUT_T = 5.5, 6.35, 2.4
NUT_SLOT_W, NUT_SLOT_T = NUT_AF + 0.3, NUT_T + 0.3
NUT_WEB = 3.0                               # plastic between the wall-side face of the boss and the nut
FLOOR_SCREW_Y = (55.0, D - 45.0)
LID_SCREW_Y = (95.0, D - 45.0)

# ------------------------------------------------------------------ front panel geometry
# Panel coordinates: u = x, v = up the slope from the floor top, d = into the box
# from the panel's outer face.  The floor's front outer rail sits in front of
# the panel, so the panel's outer face meets the floor top at y = (RW+CL)/cos.
N_IN = cq.Vector(0, COS, -math.sin(A))      # into the box, perpendicular to the panel
UP = cq.Vector(0, math.sin(A), COS)         # up the slope
P0 = cq.Vector(0, (RW + CL) / COS, FT)      # outer face at the floor top


def y_outer(z):
    """Front face of the side walls / front outer rails at height z."""
    return (z - FT) * TAN


def y_panel(z):
    """Outer face of the front panel at height z."""
    return y_outer(z) + (RW + CL) / COS


PANEL_V1 = (Z_WALL_TOP - FT) / COS          # panel length along the slope

# ------------------------------------------------------------------ screen (Elecrow CrowPanel Advanced 10.1)
# Board V1.3 (label on the owner's screen).  Outline, holes and connectors from the maker's V1.3 board
# file; glass and stack-up from the older STEP (3D file/Crowpanel P4-Advance HMI Display 10.1inch.stp),
# which has the same connector layout.
GLASS_W, GLASS_H = 235.0, 143.0
SCR_PCB_W, SCR_PCB_H = 247.0, 147.0
SCR_HOLE_DX, SCR_HOLE_DY = 241.0, 141.0     # 4 x M3 (3.2) holes, checked on the real board
GLASS_TO_PCB = 6.8
SCR_DEPTH = 16.6                            # glass front face to the tallest socket behind the PCB
WINDOW_LIP = 1.5
WINDOW_W, WINDOW_H = GLASS_W - 2 * WINDOW_LIP, GLASS_H - 2 * WINDOW_LIP
GLASS_CLEAR = 0.8                           # free gap between the glass edge and the standoffs
SCR_STANDOFF_D, SCR_PILOT_D = 5.4, 2.6      # self-tapping M3 into the standoff
SCR_V = ((ZL - FT) / 2) / COS               # screen centre, up the slope (between the grooves)
SCR_PCB_BACK = 8.5                          # glass front face to the back of the PCB
# connectors on the board's left edge as seen from the front, measured from the board centre
SCR_USB_MOUTH = 124.4                       # mouth of both USB-C sockets (0.9 beyond the board edge)
SCR_USB_V, SCR_USB_DEPTH = -10.5, 9.6       # "USB2.0" (J16, P4 OTG); socket axis behind the glass front
SCR_PWR_V = -32.2                           # "UART3-IN" (J10), side entry too, used for 5 V only
PWR_PLUG_L = 14.0                           # XH plug and wire bend beyond the board edge (estimate)
ANGLE_PLUG_L, ANGLE_PLUG_W, ANGLE_PLUG_H = 14.0, 13.0, 7.0   # head of a right-angle USB-C plug

# ------------------------------------------------------------------ internal parts
PSU_L, PSU_W, PSU_H = 129.0, 97.0, 30.0     # Mean Well LRS-100-24
PSU_X0, PSU_GAP = 22.0, 10.0
# Staggered so the screw terminals of both (rear end) can be reached from above.
PSU_Y0_UP = 49.0                            # upper supply (48 V stage)
PSU_STAGGER = 25.0
PSU_Y0 = PSU_Y0_UP + PSU_STAGGER            # lower supply (24 V stage), on the floor
PCB_W, PCB_D = 118.7, 93.0
PCB_X0, PCB_Y0, PCB_STANDOFF = 143.0, 56.0, 8.0
PCB_HOLES = [(6.0, 5.0), (113.7, 5.0), (24.5, 88.5), (94.7, 88.5)]   # KiCad, y down
# ESP32-S3-DevKitC-1 on its socket headers (J1 / J3 in the KiCad file, measured from the outline's
# top-left corner): the headers run from y 1.66 (pin 1, antenna end) to y 55.0 (pin 22, USB end).
# The two USB-C connectors therefore point towards the FRONT of the cabinet.
DEVKIT_X0, DEVKIT_X1 = 66.2, 91.6           # board edges (25.4 wide, centred on the headers)
DEVKIT_Y0, DEVKIT_Y1 = -2.3, 62.5           # antenna end .. USB end (KiCad y), VERIFY on the board
DEVKIT_Z0 = 8.5                             # female headers: DevKit PCB bottom above the controller PCB
USB_PLUG_DX = 7.0                           # USB-C connectors at +-7 mm from the DevKit centre, VERIFY
USB_PLUG_L, USB_PLUG_W, USB_PLUG_H = 30.0, 12.0, 8.0   # straight USB-C plug with strain relief

POST_X, POST_Y, POST_SX, POST_SY = PSU_X0 + PSU_W + 5.5, 106.0, 10.0, 12.0   # PSU strap post
STACK_TOP = FT + 2 * PSU_H + PSU_GAP
STRAP_T = 4.0

# 35 mm DIN rail: fuse terminals, 0 V / +24 V / PE terminals, R1, DDR-30G-5 (35 mm)
RAIL_X0, RAIL_LEN, RAIL_Y = 120.0, 155.0, 184.0     # clear of the DevKit's antenna end
RAIL_BOSS_X = (RAIL_X0 + 10.0, RAIL_X0 + 135.0)   # 125 mm apart: rail slots are on a 25 mm pitch
RAIL_BOSS_H = 5.0
TERMINAL_LEN, TERMINAL_H = 60.0, 60.0       # envelope of the parts on the rail

# ------------------------------------------------------------------ rear wall
M16_HOLE_D = 18.05           # Amphenol C091A front mount: 18 +0.1, key slot 2.8 to 19.1, panel 1-5 mm
M16_KEY_W, M16_KEY_DEPTH = 2.85, 19.15 - 18.05
M16_Z, M16_X0, M16_PITCH = 42.0, 110.0, 27.0
M16_LABELS = ["EYE", "ENC", "GUN 4", "GUN 3", "GUN 2", "GUN 1"]   # in +x order
IEC_W, IEC_H = 34.4, 70.1    # Bulgin BZV01/Z0000/10, vertical, cut-out minimum
IEC_X, IEC_Z = 55.0, 56.0
IEC_PANEL_T = 2.5            # wall thinned to this around the inlet (test print 2026-12-21: at 3.0
                             # the snap latches caught on one corner only)
USB_X, USB_Z, USB_HOLE_D = 55.0, 117.0, 24.0   # Neutrik NAUSB-W, D type, screws 19 x 24
# Seen from outside the cabinet the two flange screws are top-left and bottom-right.  (The first
# test print had them mirrored: the feed-through only fitted from behind.)  In model x, which runs
# right-to-left when looking at the rear wall from outside, top-left is +x.
USB_SCREWS = ((9.5, 12.0), (-9.5, -12.0))
# Stiffening rib on the inside of the rear wall, above the M16 row, so the wall does not bow when
# plugs are pushed in or pulled out.  Kept clear of the socket bodies and their rear nuts (room for
# pliers / a spanner and the wires), and of the mains inlet, which reaches down past it.
M16_BODY_D = 20.0                           # socket body / nut envelope behind the wall
REAR_RIB_GAP = 10.0                         # free space between the socket envelope and the rib
REAR_RIB_T, REAR_RIB_D = 4.0, 10.0          # rib height (z) and how far it stands into the box
REAR_RIB_Z0 = M16_Z + M16_BODY_D / 2 + REAR_RIB_GAP


# ------------------------------------------------------------------ helpers
def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def zcyl(x, y, d, z0, z1):
    return cq.Workplane("XY").circle(d / 2).extrude(z1 - z0).translate((x, y, z0))


def ycyl(x, z, d, y0, y1):
    c = cq.Workplane("XY").circle(d / 2).extrude(y1 - y0)
    return c.rotate((0, 0, 0), (1, 0, 0), -90).translate((x, y0, z))


def xcyl(y, z, d, x0, x1):
    return cq.Workplane("YZ").circle(d / 2).extrude(x1 - x0).translate((x0, y, z))


def profile(pts, x0, x1):
    return cq.Workplane("YZ").polyline(pts).close().extrude(x1 - x0).translate((x0, 0, 0))


def pplane(d=0.0):
    """Plane parallel to the front panel, d into the box from its outer face."""
    return cq.Plane(origin=(P0 + N_IN * d).toTuple(), xDir=(1, 0, 0), normal=(N_IN * -1).toTuple())


def pbox(u0, u1, v0, v1, d0, d1):
    """Box in panel coordinates, from d0 to d1 into the box."""
    return (cq.Workplane(pplane(d0)).center((u0 + u1) / 2, (v0 + v1) / 2)
            .rect(u1 - u0, v1 - v0).extrude(-(d1 - d0)))


def pcyl(u, v, dia, d0, d1):
    return cq.Workplane(pplane(d0)).center(u, v).circle(dia / 2).extrude(-(d1 - d0))


def behind_front():
    """Everything behind the front faces of the side walls (trims floor, lid and rails)."""
    return pbox(-50, W + 50, -200, 400, -(RW + CL), 800)


def zslab(z0, z1):
    return box(-50, W + 50, -50, D + 50, z0, z1)


def front_rails(z0, z1, x0=0.0, x1=W, inner_x=(XI0 + CL, XI1 - CL)):
    """Outer and inner rail of the front panel groove, between heights z0 and z1."""
    outer = pbox(x0, x1, -60, 400, -(RW + CL), -CL)
    inner = pbox(inner_x[0], inner_x[1], -60, 400, WT + CL, WT + CL + RW)
    return outer.union(inner).intersect(zslab(z0, z1))


def side_rails(z0, z1, y_inner0):
    """Outer and inner rails of both side-wall grooves and of the rear groove."""
    r = box(0, RW, 0, D, z0, z1).union(box(W - RW, W, 0, D, z0, z1))                 # outer, sides
    r = r.union(box(0, W, D - RW, D, z0, z1))                                           # outer, rear
    r = r.union(box(XI0 + CL, XI0 + CL + RW, y_inner0, YR0 - CL, z0, z1))               # inner, left
    r = r.union(box(XI1 - CL - RW, XI1 - CL, y_inner0, YR0 - CL, z0, z1))               # inner, right
    r = r.union(box(XI0 + CL, XI1 - CL, YR0 - CL - RW, YR0 - CL, z0, z1))               # inner, rear
    return r.intersect(behind_front())


def screw_joints(part, ys, z0, z1, nut_from_top):
    """Bosses on the inner rails with a captive-nut slot, clearance holes through rails and bosses."""
    zc = (z0 + z1) / 2
    for y in ys:
        for left in (True, False):
            if left:
                bx0, bx1 = XI0 + CL, XI0 + CL + BOSS_L
                nx0 = bx0 + NUT_WEB
            else:
                bx0, bx1 = XI1 - CL - BOSS_L, XI1 - CL
                nx0 = bx1 - NUT_WEB - NUT_SLOT_T
            part = part.union(box(bx0, bx1, y - BOSS_W / 2, y + BOSS_W / 2, z0, z1))
            part = part.cut(xcyl(y, zc, SCREW_D, -1, W + 1).intersect(
                box(-1, bx1 + 0.1, -1, D + 1, -1, 300) if left else box(bx0 - 0.1, W + 1, -1, D + 1, -1, 300)))
            if nut_from_top:
                # flats against the slot sides, a corner points down: the nut centres itself on the hole
                part = part.cut(box(nx0, nx0 + NUT_SLOT_T, y - NUT_SLOT_W / 2, y + NUT_SLOT_W / 2,
                                    zc - NUT_AC / 2 - 0.1, z1 + 1))
            else:
                # slot open towards -y; the nut slides in until it stops at the hole
                part = part.cut(box(nx0, nx0 + NUT_SLOT_T, y - BOSS_W / 2 - 1, y + NUT_AC / 2 + 0.1,
                                    zc - NUT_SLOT_W / 2, zc + NUT_SLOT_W / 2))
    return part


def wall_holes(part, x0, x1):
    for y in FLOOR_SCREW_Y:
        part = part.cut(xcyl(y, FT + GD / 2, WALL_HOLE_D, x0 - 1, x1 + 1))
    for y in LID_SCREW_Y:
        part = part.cut(xcyl(y, ZL - GD / 2, WALL_HOLE_D, x0 - 1, x1 + 1))
    return part


# ------------------------------------------------------------------ parts
def make_floor():
    f = box(0, W, 0, D, 0, FT)
    f = f.union(side_rails(FT, FT + GD, y_inner0=y_panel(FT + GD) + (WT + CL + RW) / COS + 0.5))
    f = f.union(front_rails(FT, FT + GD))
    f = screw_joints(f, FLOOR_SCREW_Y, FT, FT + GD, nut_from_top=True)

    # supply stack: locating ribs for the lower supply, strap post
    px1, py1 = PSU_X0 + PSU_W, PSU_Y0 + PSU_L
    for y0 in (PSU_Y0 + 2, PSU_Y0 + 92):
        f = f.union(box(px1 + 0.5, px1 + 2.5, y0, y0 + 20, FT, FT + 8))
    for x0 in (PSU_X0 + 6, PSU_X0 + 80):
        f = f.union(box(x0, x0 + 10, PSU_Y0 - 3, PSU_Y0 - 0.5, FT, FT + 6))
        f = f.union(box(x0, x0 + 10, py1 + 0.5, py1 + 3, FT, FT + 6))
    f = f.union(box(POST_X - POST_SX / 2, POST_X + POST_SX / 2, POST_Y - POST_SY / 2, POST_Y + POST_SY / 2,
                    FT, STACK_TOP + 0.5))
    f = f.cut(zcyl(POST_X, POST_Y, INSERT_D, STACK_TOP + 0.5 - INSERT_DEPTH, STACK_TOP + 2))

    # controller PCB standoffs, DIN rail bosses (inserts from above)
    for hx, hy in PCB_HOLES:
        x, y = PCB_X0 + hx, PCB_Y0 + (PCB_D - hy)
        f = f.union(zcyl(x, y, 9.0, FT, FT + PCB_STANDOFF))
        f = f.cut(zcyl(x, y, INSERT_D, FT + PCB_STANDOFF - INSERT_DEPTH, FT + PCB_STANDOFF + 1))
    for x in RAIL_BOSS_X:
        f = f.union(zcyl(x, RAIL_Y, 10.0, FT, FT + RAIL_BOSS_H + 3))
        f = f.cut(zcyl(x, RAIL_Y, INSERT_D, FT + RAIL_BOSS_H + 3 - INSERT_DEPTH, FT + RAIL_BOSS_H + 4))
    return f


def make_lid():
    l = box(0, W, 0, D, ZL, ZL + LT).intersect(behind_front())
    l = l.union(side_rails(ZL - GD, ZL, y_inner0=y_panel(ZL) + (WT + CL + RW) / COS + 0.5))
    l = l.union(front_rails(ZL - GD, ZL))
    return screw_joints(l, LID_SCREW_Y, ZL - GD, ZL, nut_from_top=False)


def make_side_wall(left=True):
    zb, zt = FT, Z_WALL_TOP
    zbn, ztn = Z_RIB0, Z_RIB1
    yo, yp = y_outer, y_panel
    # full depth between the notches (outer ribs in front of the panel / behind the rear wall),
    # set back where the floor's and lid's outer rails run across
    pts = [(yp(zb), zb), (YR1, zb), (YR1, zbn), (D, zbn), (D, ztn), (YR1, ztn), (YR1, zt),
           (yp(zt), zt), (yp(ztn), ztn), (yo(ztn), ztn), (yo(zbn), zbn), (yp(zbn), zbn)]
    x0, x1 = (XO0, XI0) if left else (XI1, XO1)
    w = profile(pts, x0, x1)

    # channel ribs on the inner face
    rx0, rx1 = (XI0, XI0 + CH) if left else (XI1 - CH, XI1)
    ribs = box(rx0, rx1, YR1 + CL, D, zbn, ztn).union(box(rx0, rx1, YR0 - CL - RW, YR0 - CL, zbn, ztn))
    ribs = ribs.union(pbox(rx0, rx1, -60, 400, -(RW + CL), -CL).union(pbox(rx0, rx1, -60, 400, WT + CL, WT + CL + RW))
                      .intersect(zslab(zbn, ztn)))
    w = w.union(ribs)
    w = wall_holes(w, x0, x1)

    # ventilation slots: low row along the supplies, high row near the rear
    for i in range(12):
        y = 85 + i * 9
        w = w.cut(box(x0 - 1, x1 + 1, y, y + 3, 26, 56))
    for i in range(8):
        y = 165 + i * 9
        w = w.cut(box(x0 - 1, x1 + 1, y, y + 3, 100, 150))
    if left:   # slot for the supply strap's tab
        w = w.cut(box(x0 - 1, x1 + 1, POST_Y - 5.5, POST_Y + 5.5, STACK_TOP + 0.3, STACK_TOP + 0.9 + STRAP_T))
    return w


def make_rear_wall():
    x0, x1 = XI0 + CL, XI1 - CL
    r = box(x0, x1, YR0, YR1, FT, Z_WALL_TOP)
    for i in range(6):
        x = M16_X0 + i * M16_PITCH
        r = r.cut(ycyl(x, M16_Z, M16_HOLE_D, YR0 - 1, YR1 + 1))
        # key slot pointing down: pin 2 (180 deg / 3-pole) or pin 3 (240 deg) ends up at the top
        r = r.cut(box(x - M16_KEY_W / 2, x + M16_KEY_W / 2, YR0 - 1, YR1 + 1,
                      M16_Z - (M16_HOLE_D / 2 + M16_KEY_DEPTH), M16_Z))
    r = r.cut(box(IEC_X - IEC_W / 2, IEC_X + IEC_W / 2, YR0 - 1, YR1 + 1, IEC_Z - IEC_H / 2, IEC_Z + IEC_H / 2))
    r = r.cut(box(IEC_X - IEC_W / 2 - 4, IEC_X + IEC_W / 2 + 4, YR0 - 1, YR1 - IEC_PANEL_T,
                  IEC_Z - IEC_H / 2 - 4, IEC_Z + IEC_H / 2 + 4))
    r = r.cut(ycyl(USB_X, USB_Z, USB_HOLE_D, YR0 - 1, YR1 + 1))
    for sx, sz in USB_SCREWS:
        r = r.cut(ycyl(USB_X + sx, USB_Z + sz, 3.2, YR0 - 1, YR1 + 1))
    # stiffening rib: from right of the mains inlet to just short of the right side-wall channel
    rib_x0 = IEC_X + IEC_W / 2 + 4 + 4
    rib_x1 = XI1 - CH - 0.5
    r = r.union(box(rib_x0, rib_x1, YR0 - REAR_RIB_D, YR0 + 0.1, REAR_RIB_Z0, REAR_RIB_Z0 + REAR_RIB_T))
    labels = [(M16_X0 + i * M16_PITCH, M16_Z + 17, s) for i, s in enumerate(M16_LABELS)] + [(USB_X, USB_Z + 20, "USB")]
    for x, z, s in labels:
        plane = cq.Plane(origin=(x, YR1, z), xDir=(-1, 0, 0), normal=(0, 1, 0))
        r = r.cut(cq.Workplane(plane).text(s, 5.5, -0.6, combine=False))
    return r


def make_panel():
    x0, x1 = XI0 + CL, XI1 - CL
    p = pbox(x0, x1, -20, PANEL_V1 + 20, 0, WT).intersect(zslab(FT, Z_WALL_TOP))
    p = p.cut(pbox(W / 2 - WINDOW_W / 2, W / 2 + WINDOW_W / 2, SCR_V - WINDOW_H / 2, SCR_V + WINDOW_H / 2, -1, WT + 1))
    for sx in (-1, 1):
        for sy in (-1, 1):
            u, v = W / 2 + sx * SCR_HOLE_DX / 2, SCR_V + sy * SCR_HOLE_DY / 2
            p = p.union(pcyl(u, v, SCR_STANDOFF_D, WT - 0.1, WT + GLASS_TO_PCB))
            p = p.cut(pcyl(u, v, SCR_PILOT_D, WT, WT + GLASS_TO_PCB + 1))
    # flat on the standoffs next to the glass (their round side would be only 0.3 mm from it)
    gu = GLASS_W / 2 + GLASS_CLEAR
    return p.cut(pbox(W / 2 - gu, W / 2 + gu, 0, PANEL_V1, WT, WT + GLASS_TO_PCB + 1))


def make_strap():
    s = box(XO0 + 1.0, POST_X + POST_SX / 2, POST_Y - 5, POST_Y + 5, STACK_TOP + 0.5, STACK_TOP + 0.5 + STRAP_T)
    return s.cut(zcyl(POST_X, POST_Y, SCREW_D, STACK_TOP, STACK_TOP + 10))


def make_spacer():
    z0 = FT + PSU_H
    y0, y1 = PSU_Y0, PSU_Y0_UP + PSU_L        # where the two supplies overlap
    ring = box(PSU_X0, PSU_X0 + PSU_W, y0, y1, z0, z0 + PSU_GAP)
    return ring.cut(box(PSU_X0 + 8, PSU_X0 + PSU_W - 8, y0 + 8, y1 - 8, z0 - 1, z0 + PSU_GAP + 1))


def dummies():
    """Stand-ins for the purchased parts, for the preview and the collision check."""
    out = []
    for k in range(2):
        z0 = FT + k * (PSU_H + PSU_GAP)
        y0 = PSU_Y0 if k == 0 else PSU_Y0_UP
        out.append(box(PSU_X0, PSU_X0 + PSU_W, y0, y0 + PSU_L, z0, z0 + PSU_H))
    z = FT + PCB_STANDOFF
    out.append(box(PCB_X0, PCB_X0 + PCB_W, PCB_Y0, PCB_Y0 + PCB_D, z, z + 1.6))
    # DevKit: KiCad y runs towards the front of the cabinet (model y = PCB_Y0 + PCB_D - y)
    kz = z + 1.6 + DEVKIT_Z0
    out.append(box(PCB_X0 + DEVKIT_X0, PCB_X0 + DEVKIT_X1, PCB_Y0 + PCB_D - DEVKIT_Y1, PCB_Y0 + PCB_D - DEVKIT_Y0,
                   kz, kz + 1.6 + 3.3))                                                   # DevKit
    out.append(devkit_usb_plugs())
    for x0 in (PCB_X0 + 2, PCB_X0 + PCB_W - 10):                                            # terminals
        out.append(box(x0, x0 + 8, PCB_Y0 + 5, PCB_Y0 + 80, z + 1.6, z + 16))
    z = FT + RAIL_BOSS_H + 3
    out.append(box(RAIL_X0, RAIL_X0 + RAIL_LEN, RAIL_Y - 17.5, RAIL_Y + 17.5, z, z + 7.5))      # rail
    out.append(box(RAIL_X0 + 2, RAIL_X0 + RAIL_LEN - 2, RAIL_Y - TERMINAL_LEN / 2, RAIL_Y + TERMINAL_LEN / 2,
                   z + 7.5, z + TERMINAL_H))                                                     # rail parts
    for i in range(6):                                                                          # M16 bodies
        out.append(ycyl(M16_X0 + i * M16_PITCH, M16_Z, M16_BODY_D, YR0 - 28, YR0))
    out.append(box(IEC_X - IEC_W / 2, IEC_X + IEC_W / 2, YR1 - IEC_PANEL_T - 27.4, YR1 - IEC_PANEL_T,
                   IEC_Z - IEC_H / 2, IEC_Z + IEC_H / 2))                                        # mains inlet
    # screen: glass + LCD, PCB and a box for everything behind the PCB (conservative)
    out.append(pbox(W / 2 - GLASS_W / 2, W / 2 + GLASS_W / 2, SCR_V - GLASS_H / 2, SCR_V + GLASS_H / 2,
                    WT, WT + GLASS_TO_PCB))
    out.append(pbox(W / 2 - SCR_PCB_W / 2, W / 2 + SCR_PCB_W / 2, SCR_V - SCR_PCB_H / 2, SCR_V + SCR_PCB_H / 2,
                    WT + GLASS_TO_PCB, WT + SCR_DEPTH))
    return out


def devkit_usb_plugs():
    """Envelope of two straight USB-C plugs in the DevKit (they leave towards the front)."""
    z = FT + PCB_STANDOFF + 1.6 + DEVKIT_Z0 + 1.6
    yf = PCB_Y0 + PCB_D - DEVKIT_Y1
    xc = PCB_X0 + (DEVKIT_X0 + DEVKIT_X1) / 2
    plugs = None
    for dx in (-USB_PLUG_DX, USB_PLUG_DX):
        b = box(xc + dx - USB_PLUG_W / 2, xc + dx + USB_PLUG_W / 2, yf - USB_PLUG_L, yf, z - 1, z - 1 + USB_PLUG_H)
        plugs = b if plugs is None else plugs.union(b)
    return plugs


def screen_plugs():
    """Envelopes of the two plugs in the screen's side edge (left as seen from the front): a right-angle
    USB-C plug in "USB2.0" and the XH power plug in "UART3-IN"; both cables turn to the rear."""
    um, v, d = W / 2 - SCR_USB_MOUTH, SCR_V + SCR_USB_V, WT + SCR_USB_DEPTH
    usb = pbox(um - ANGLE_PLUG_L, um, v - ANGLE_PLUG_W / 2, v + ANGLE_PLUG_W / 2,
               d - ANGLE_PLUG_H / 2, d + ANGLE_PLUG_H / 2)
    usb = usb.union(pcyl(um - ANGLE_PLUG_L + 4.5, v, 5.0, d, d + 25))
    ue, v, d = W / 2 - SCR_PCB_W / 2, SCR_V + SCR_PWR_V, WT + SCR_PCB_BACK
    pwr = pbox(ue - PWR_PLUG_L, ue, v - 7, v + 7, d, d + 7)
    return usb, pwr.union(pbox(ue - PWR_PLUG_L, ue - PWR_PLUG_L + 5, v - 5, v + 5, d, d + 25))


def make_parts():
    return {"floor": make_floor(), "wall_left": make_side_wall(True), "wall_right": make_side_wall(False),
            "rear_wall": make_rear_wall(), "front_panel": make_panel(), "lid": make_lid(),
            "psu_strap": make_strap(), "psu_spacer": make_spacer()}


def make_fit_tests(parts):
    """Small pieces to print first: groove + nut boss, wall with a screw hole, rear-wall sockets,
    groove-width gauge, one insert standoff."""
    y = FLOOR_SCREW_Y[0]
    rail = parts["floor"].intersect(box(-1, XI0 + CL + BOSS_L + 1, y - 20, y + 20, -1, FT + GD + 1))
    wall = parts["wall_left"].intersect(box(-1, 20, y - 20, y + 20, FT, FT + 30))
    rear = parts["rear_wall"].intersect(box(IEC_X - 25, M16_X0 + M16_PITCH / 2, YR0 - REAR_RIB_D - 1, YR1 + 1, FT, 140))
    # one controller-board standoff with its vertical insert pocket
    hx, hy = PCB_HOLES[0]
    sx, sy = PCB_X0 + hx, PCB_Y0 + (PCB_D - hy)
    insert = parts["floor"].intersect(box(sx - 10, sx + 10, sy - 10, sy + 10, -1, FT + PCB_STANDOFF + 1))
    # second round: only the mains inlet and the USB feed-through (both changed after round 1)
    inlet = parts["rear_wall"].intersect(box(IEC_X - IEC_W / 2 - 9, IEC_X + IEC_W / 2 + 7.5, YR0 - 1, YR1 + 1,
                                             FT, USB_Z + 30))
    return {"fit_rail": rail, "fit_wall": wall, "fit_rear": rear, "fit_grooves": make_groove_gauge(),
            "fit_insert": insert, "fit_inlet_usb": inlet}


def make_groove_gauge():
    """Block with grooves 4.1 / 4.2 / 4.3 / 4.4 mm wide, 12 deep, width engraved next to each:
    push a printed 4 mm plate (fit_wall) into each and pick the snug one -> CL = (width - 4) / 2."""
    widths = (4.1, 4.2, 4.3, 4.4)
    g = box(0, 70, 0, 26, 0, FT + GD)
    for i, wd in enumerate(widths):
        x = 9 + i * 16
        g = g.cut(box(x - wd / 2, x + wd / 2, -1, 27, FT, FT + GD + 1))
        g = g.cut(cq.Workplane(cq.Plane(origin=(x + 5.5, 13, FT + GD), xDir=(0, 1, 0), normal=(0, 0, 1)))
                  .text(f"{wd:.1f}", 4.0, -0.6, combine=False))
    return g


# ------------------------------------------------------------------ print orientation
def lay_flat(name, p):
    """Rotate a part onto its print face (outside face on the bed) and put it at z = 0."""
    if name in ("wall_left", "fit_wall"):
        p = p.rotate((0, 0, 0), (0, 1, 0), -90)
    elif name == "wall_right":
        p = p.rotate((0, 0, 0), (0, 1, 0), 90)
    elif name in ("rear_wall", "fit_rear", "fit_inlet_usb"):
        p = p.rotate((0, 0, 0), (1, 0, 0), -90)
    elif name == "front_panel":
        p = p.rotate((0, 0, 0), (1, 0, 0), -(90 - TILT))
    elif name == "lid":
        p = p.rotate((0, 0, 0), (1, 0, 0), 180)
    bb = p.val().BoundingBox()
    return p.translate((-bb.xmin, -bb.ymin, -bb.zmin))


def compound(items):
    return cq.Compound.makeCompound([i.val() for i in items])


if __name__ == "__main__":
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "out")
    os.makedirs(out, exist_ok=True)
    for f in os.listdir(out):
        if f.startswith("cabinet_"):
            os.remove(os.path.join(out, f))
    parts = make_parts()
    tests = make_fit_tests(parts)
    for name, p in list(parts.items()) + list(tests.items()):
        flat = lay_flat(name, p)
        exporters.export(flat, os.path.join(out, f"cabinet_{name}.step"))
        exporters.export(flat, os.path.join(out, f"cabinet_{name}.stl"), tolerance=0.05, angularTolerance=0.2)
        bb = flat.val().BoundingBox()
        print(f"{name:12s} {bb.xlen:6.1f} x {bb.ylen:6.1f} x {bb.zlen:5.1f}  {p.val().Volume() / 1000:6.1f} cm3")

    opt = {"width": 1100, "height": 760, "showAxes": False, "showHidden": False,
           "strokeWidth": 0.5, "marginLeft": 30, "marginTop": 30, "projectionDir": (0, 0, 1)}

    def view(items, name, azimuth, elevation):
        c = cq.Workplane("XY").add(compound(items)).translate((-W / 2, -D / 2, 0))
        c = c.rotate((0, 0, 0), (0, 0, 1), azimuth).rotate((0, 0, 0), (1, 0, 0), elevation - 90)
        exporters.export(c, os.path.join(out, f"preview_{name}.svg"), opt=opt)   # not committed

    shell = [parts[k] for k in ("floor", "wall_left", "wall_right", "rear_wall", "front_panel", "lid")]
    view([parts[k] for k in ("floor", "wall_left", "rear_wall", "psu_strap", "psu_spacer")] + dummies(), "open", 25, 50)
    view(shell, "rear", 205, 25)
    view(shell, "front", -30, 20)
    bb = compound(shell).BoundingBox()
    print("overall", round(bb.xlen, 1), round(bb.ylen, 1), round(bb.zlen, 1))
