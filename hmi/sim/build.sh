#!/bin/sh
# Build and run the HMI simulator on Linux; writes PNG screenshots to out/.
# Needs: g++, gcc, git, python3 with Pillow.  Fetches LVGL 9.1.0 and
# ArduinoJson 7.2.1 into .deps/ on the first run.
set -e
cd "$(dirname "$0")"
mkdir -p .deps out obj
[ -d .deps/lvgl ] || git clone -q --depth 1 -b v9.1.0 https://github.com/lvgl/lvgl.git .deps/lvgl
[ -d .deps/ArduinoJson ] || git clone -q --depth 1 -b v7.2.1 https://github.com/bblanchon/ArduinoJson.git .deps/ArduinoJson
CF="-O1 -I. -I.deps -I.deps/lvgl -I../main -DLV_CONF_INCLUDE_SIMPLE -DLV_CONF_PATH=lv_conf.h"
if [ ! -f obj/liblvgl.a ]; then
  echo "compiling LVGL (once)..."
  find .deps/lvgl/src -name '*.c' | xargs -P 8 -I{} sh -c 'o=obj/$(echo {} | sed s.^[.]deps/.. | tr / _).o; gcc '"$CF"' -c {} -o $o'
  ar rcs obj/liblvgl.a obj/*.o
  rm -f obj/*.o
fi
gcc $CF -c ../main/ui/fonts/*.c 2>/dev/null || for f in ../main/ui/fonts/*.c; do gcc $CF -c "$f" -o "obj/$(basename "$f" .c).o"; done
mv -f *.o obj/ 2>/dev/null || true
g++ -std=c++17 $CF -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers \
    -I.deps/ArduinoJson/src sim_main.cpp ../main/ui/ui.cpp ../main/app/app.cpp ../main/app/protocol.cpp \
    obj/font_*.o obj/liblvgl.a -lm -o obj/hmi_sim
obj/hmi_sim
python3 -c "
import glob
from PIL import Image
for p in sorted(glob.glob('out/*.ppm')):
    Image.open(p).save(p[:-4] + '.png'); __import__('os').remove(p)
"
echo "screenshots in $(pwd)/out"
