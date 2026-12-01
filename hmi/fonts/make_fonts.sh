#!/bin/sh
# Generate the LVGL bitmap fonts used by the HMI from the TTFs in this folder.
set -e
cd "$(dirname "$0")"
OUT=../main/ui/fonts
CONV="npx --yes lv_font_conv@1.5.2"
# Latin + digits + punctuation, Hebrew letters and maqaf, a few symbols (deg, middle dot, multiply, dashes, bullet, ellipsis)
RANGE="0x20-0x7E,0x5BE,0x5D0-0x5EA,0x5F3-0x5F4,0xB0,0xB7,0xD7,0x2013,0x2014,0x2022,0x2026"
# LV_SYMBOL_* icons used by the UI
SYM="61441,61448,61451,61452,61453,61457,61459,61461,61465,61468,61473,61478,61479,61480,61502,61507,61512,61515,61516,61517,61521,61522,61523,61524,61543,61544,61550,61552,61553,61556,61559,61560,61561,61563,61587,61589,61636,61637,61639,61641,61664,61671,61674,61683,61724,61732,61787,61931,62016,62017,62018,62019,62020,62087,62099,62212,62189,62810,63426,63650"
gen() {   # name ttf size [range]  (icons are added only with the default range)
  if [ -n "$4" ]; then
    $CONV --no-compress --no-prefilter --bpp 4 --size "$3" --format lvgl \
      --font "$2" -r "$4" --lv-include lvgl.h -o "$OUT/$1.c"
  else
    $CONV --no-compress --no-prefilter --bpp 4 --size "$3" --format lvgl \
      --font "$2" -r "$RANGE" \
      --font FontAwesome5-Solid+Brands+Regular.woff -r "$SYM" \
      --lv-include lvgl.h -o "$OUT/$1.c"
  fi
  # LVGL 9 has no LV_VERSION_CHECK: keep the font const (matches LV_FONT_DECLARE)
  python3 - "$OUT/$1.c" <<'PY'
import sys
p = sys.argv[1]; L = open(p).read().split("\n")
for i in range(len(L) - 1):
    if L[i] == "#if LV_VERSION_CHECK(8, 0, 0)" and L[i + 1].startswith("const lv_font_t"):
        L[i] = "#if 1"
open(p, "w").write("\n".join(L))
PY
}
gen font_he_20      NotoSansHebrew-Regular.ttf 20
gen font_he_26      NotoSansHebrew-Regular.ttf 26
gen font_he_bold_26 NotoSansHebrew-Bold.ttf    26
gen font_he_bold_34 NotoSansHebrew-Bold.ttf    34
# big numbers: digits and a few signs only
DIGITS="0x20,0x2C-0x3A,0x25,0x2F,0x2014"
gen font_he_bold_56 NotoSansHebrew-Bold.ttf    56
gen font_he_bold_84 NotoSansHebrew-Bold.ttf    84 "$DIGITS"
echo done
