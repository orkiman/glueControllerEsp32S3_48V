#!/usr/bin/env python3
"""Draws docs/cabinet/floor-assembly.svg: where the parts go on the printed floor (top view, supply stack
from the side).  Positions come from hardware/cabinet/cabinet.py.
Run from the repository root: python3 tools/cabinet/gen_floor_assembly.py"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "hardware", "cabinet"))
import cabinet as c  # noqa: E402

S, OX, OY = 3.0, 40, 100
o = []


def r(x0, x1, y0, y1, fill, stroke="#222", dash="", w=2, op=1.0):
    o.append(f'<rect x="{OX + x0 * S:.1f}" y="{OY + (c.D - y1) * S:.1f}" width="{(x1 - x0) * S:.1f}" height="{(y1 - y0) * S:.1f}" '
             f'fill="{fill}" fill-opacity="{op}" stroke="{stroke}" stroke-width="{w}" stroke-dasharray="{dash}"/>')


def raw_text(px, py, s, size=22, col="#111", bold=False):
    o.append(f'<text x="{px:.1f}" y="{py:.1f}" font-size="{size}" fill="{col}" text-anchor="middle" direction="rtl" '
             f'font-weight="{700 if bold else 400}">{s}</text>')


def t(x, y, s, size=22, col="#111", bold=False):
    raw_text(OX + x * S, OY + (c.D - y) * S, s, size, col, bold)


def dot(x, y, n):
    px, py = OX + x * S, OY + (c.D - y) * S
    o.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="13" fill="#d62828" stroke="#fff" stroke-width="2"/>')
    raw_text(px, py + 6, n, 17, "#fff", True)


# ---- top view
r(0, c.W, 0, c.D, "#e9edf0", w=3)
r(c.XI0, c.XI1, 12, c.YR0, "#f7f9fa", "#aab4bc", w=1)
px0, px1 = c.PSU_X0, c.PSU_X0 + c.PSU_W
r(px0, px1, c.PSU_Y0, c.PSU_Y0 + c.PSU_L, "#cfe0f5", "#1f5fa8")
r(px0, px1, c.PSU_Y0 + c.PSU_L - 12, c.PSU_Y0 + c.PSU_L, "#1f5fa8", "#1f5fa8", op=0.55)
r(px0, px1, c.PSU_Y0_UP, c.PSU_Y0_UP + c.PSU_L, "#f6dfb8", "#b26a00", "9 5", op=0.85)
r(px0, px1, c.PSU_Y0_UP + c.PSU_L - 12, c.PSU_Y0_UP + c.PSU_L, "#b26a00", "#b26a00", op=0.55)
xm = (px0 + px1) / 2
t(xm, 206, "הדקי ספק תחתון", 18, "#1f5fa8", True)
t(xm, 185, "ספק תחתון (24V)", 19, "#123c6b", True)
t(xm, 157, "הדקי ספק עליון", 18, "#7a4800", True)
t(xm, 128, "ספק עליון (24V)", 22, "#7a4800", True)
t(xm, 119, "בטור לתחתון, יחד 48V", 18, "#7a4800")
t(xm, 94, "מונח על המסגרת,", 18, "#7a4800")
t(xm, 86, "25 מ״מ קדימה מהתחתון", 18, "#7a4800")
r(c.POST_X - 5, c.POST_X + 5, c.POST_Y - 6, c.POST_Y + 6, "#8b97a1")
bx0, by0 = c.PCB_X0, c.PCB_Y0
r(bx0, bx0 + c.PCB_W, by0, by0 + c.PCB_D, "#cdeccf", "#1f7a35")
r(bx0 + c.DEVKIT_X0, bx0 + c.DEVKIT_X1, by0 + c.PCB_D - c.DEVKIT_Y1, by0 + c.PCB_D - c.DEVKIT_Y0, "#2b2b2b", "#000")
xd = bx0 + (c.DEVKIT_X0 + c.DEVKIT_X1) / 2
t(xd, 122, "ESP32", 18, "#fff", True)
t(xd, 90, "USB", 17, "#ffd166", True)
ax, ay = OX + xd * S, OY + (c.D - 84) * S
o.append(f'<path d="M{ax:.0f} {ay:.0f} v46 m-9 -12 l9 13 l9 -13" fill="none" stroke="#d62828" stroke-width="4"/>')
t(176, 100, "כרטיס הבקר", 24, "#14532d", True)
t(176, 91, "USB לכיוון המסך", 18, "#14532d")
r(c.RAIL_X0, c.RAIL_X0 + c.RAIL_LEN, c.RAIL_Y - 17.5, c.RAIL_Y + 17.5, "#dfe3e6", "#555")
t(192.5, 187, "פס DIN, באורך 155 מ״מ", 22, "#222", True)
t(192.5, 177, "נתיכים, מהדקים וממיר 5V", 18, "#444")
for i, (hx, hy) in enumerate(c.PCB_HOLES):
    dot(c.PCB_X0 + hx, c.PCB_Y0 + c.PCB_D - hy, str(i + 1))
for i, x in enumerate(c.RAIL_BOSS_X):
    dot(x, c.RAIL_Y, str(i + 5))
dot(c.POST_X, c.POST_Y, "7")
t(c.W / 2, 235, "אחור: שקעים, חשמל ו-USB", 24, "#333", True)
t(c.W / 2, 24, "קדימה: מסך", 24, "#333", True)
raw_text(OX + c.W * S / 2, 48, "מבט מלמעלה על הרצפה", 32, bold=True)
raw_text(OX + c.W * S / 2, 80, "עיגול אדום = אינסרט M3 (7 בסך הכול, מספר 7 בראש העמוד)", 20, "#b01919")

# ---- supply stack from the right-hand side: front on the left
SX, SY, K = 1010, 560, 3.0


def q(y0, y1, z0, z1, fill, stroke, w=2):
    o.append(f'<rect x="{SX + (y0 - 40) * K:.1f}" y="{SY - z1 * K:.1f}" width="{(y1 - y0) * K:.1f}" height="{(z1 - z0) * K:.1f}" '
             f'fill="{fill}" stroke="{stroke}" stroke-width="{w}"/>')


def qt(y, z, s, size=20, col="#111", bold=False):
    raw_text(SX + (y - 40) * K, SY - z * K, s, size, col, bold)


zf, h, g, top = c.FT, c.PSU_H, c.PSU_GAP, c.STACK_TOP
q(40, 215, 0, zf, "#8b97a1", "#333")
q(c.PSU_Y0, c.PSU_Y0 + c.PSU_L, zf, zf + h, "#cfe0f5", "#1f5fa8")
q(c.PSU_Y0 + c.PSU_L - 12, c.PSU_Y0 + c.PSU_L, zf + 8, zf + h, "#7fa6d6", "#1f5fa8")
q(c.PSU_Y0, c.PSU_Y0_UP + c.PSU_L, zf + h, zf + h + g, "#c98a4b", "#7a4800")
q(c.PSU_Y0_UP, c.PSU_Y0_UP + c.PSU_L, zf + h + g, top, "#f6dfb8", "#b26a00")
q(c.PSU_Y0_UP + c.PSU_L - 12, c.PSU_Y0_UP + c.PSU_L, zf + h + g + 8, top, "#d9a441", "#b26a00")
q(c.POST_Y - 5, c.POST_Y + 5, top + 0.5, top + 0.5 + c.STRAP_T, "#c1440e", "#7a2a08")
qt(138, zf + 12, "ספק תחתון", 22, "#123c6b", True)
qt(126, zf + h + 3, "מסגרת מודפסת 10 מ״מ", 18, "#fff", True)
qt(113, zf + h + g + 12, "ספק עליון", 22, "#7a4800", True)
qt(c.POST_Y, top + 9, "פס הידוק", 20, "#c1440e", True)
qt(200, top - 6, "הדקים מאחור", 19, "#333", True)
qt(60, -9, "קדימה (מסך)", 19, "#333", True)
qt(195, -9, "אחור", 19, "#333", True)
raw_text(SX + 262, 250, "ערימת הספקים מהצד", 28, bold=True)

steps = ["1. פס DIN: ‏2 ברגי M3×8 עם דסקית, אינסרטים 5–6", "2. כרטיס הבקר: ‏4 ברגי M3×6, אינסרטים 1–4",
         "3. ספק תחתון, מסגרת, ספק עליון: בלי ברגים", "4. דופן שמאל בחריץ שלה",
         "5. פס הידוק: בורג M3×10 אחד, אינסרט 7"]
raw_text(SX + 262, 660, "סדר ההרכבה", 26, bold=True)
for i, s in enumerate(steps):
    raw_text(SX + 262, 700 + i * 36, s, 21)

svg = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1580 920" font-family="Assistant, Heebo, Arial, sans-serif">'
       f'<rect width="1580" height="920" fill="#fff"/>{"".join(o)}</svg>\n')
out = os.path.join(ROOT, "docs", "cabinet", "floor-assembly.svg")
open(out, "w").write(svg)
print("wrote", out)
