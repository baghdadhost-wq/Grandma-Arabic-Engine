#!/usr/bin/env sh
# Reproduce the REAL LVGL 9.3 + FreeType render of Grandma-Arabic-Engine output.
# LVGL is NOT bundled (public). This script fetches it and builds the demo.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
WORK="${1:-/tmp/gae_lvgl_build}"
mkdir -p "$WORK" && cd "$WORK"
[ -d lvgl ] || git clone --depth 1 -b release/v9.3 https://github.com/lvgl/lvgl.git
cp "$HERE/lv_conf.h" "$WORK/lv_conf.h"
cp "$HERE/lv_conf.h" lvgl/lv_conf.h
FT_CFLAGS="$(pkg-config --cflags freetype2)"
( cd lvgl && rm -rf build && mkdir build && cd build \
  && cmake .. -DLV_CONF_PATH="$WORK/lvgl/lv_conf.h" -DCMAKE_BUILD_TYPE=Release \
       -DCMAKE_C_FLAGS="$FT_CFLAGS" -DLV_CONF_BUILD_DISABLE_EXAMPLES=1 -DLV_CONF_BUILD_DISABLE_DEMOS=1 \
  && make -j4 )
gcc -std=c11 -O2 -DLV_CONF_PATH="\"$WORK/lv_conf.h\"" \
  -I"$WORK" -I"$ROOT/include" -I"$ROOT/arabic" $(pkg-config --cflags freetype2) \
  "$HERE/render_lvgl.c" "$ROOT"/src/gae_*.c \
  "$WORK"/lvgl/build/lib/liblvgl.a \
  $(pkg-config --libs freetype2) -lpng -lm -lpthread \
  -o "$WORK/gae_lvgl"
"$WORK/gae_lvgl"
echo "PNG: $WORK/lvgl_render.png"
