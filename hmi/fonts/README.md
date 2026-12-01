# Fonts

- `NotoSansHebrew-Regular.ttf`, `NotoSansHebrew-Bold.ttf` — Noto Sans Hebrew
  (Google / Noto project), SIL Open Font License 1.1
  (https://openfontlicense.org).  Covers Hebrew, Latin and digits.
- `FontAwesome5-Solid+Brands+Regular.woff` — copied from LVGL 9.1
  (`scripts/built_in_font`), Font Awesome Free, SIL OFL 1.1; used only for
  the LV_SYMBOL_* icons.

`make_fonts.sh` converts them into the LVGL C fonts in `../main/ui/fonts/`
(needs Node.js; it fetches lv_font_conv 1.5.2 with npx).
