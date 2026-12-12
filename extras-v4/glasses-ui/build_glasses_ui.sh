#!/usr/bin/env bash
# Build the simulated Even G2 Arabic UI (LVGL 9.3 + FreeType, offscreen) and
# render the screens to PNGs. LVGL is fetched (not bundled); reuses the lvgl-render
# build tree if present.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
W="${1:-/tmp/gae_lvgl_build}"
OUT="${GUI_OUT:-$ROOT/screenshots}"
mkdir -p "$OUT"

if [ ! -f "$W/lvgl/build/lib/liblvgl.a" ]; then
  mkdir -p "$W" && cd "$W"
  [ -d lvgl ] || git clone --depth 1 -b release/v9.3 https://github.com/lvgl/lvgl.git
  cp "$ROOT/lvgl-render/lv_conf.h" "$W/lvgl/lv_conf.h"
  FT_CFLAGS="$(pkg-config --cflags freetype2)"
  ( cd lvgl && rm -rf build && mkdir build && cd build \
    && cmake .. -DLV_CONF_PATH="$W/lvgl/lv_conf.h" -DCMAKE_BUILD_TYPE=Release \
         -DCMAKE_C_FLAGS="$FT_CFLAGS" -DLV_CONF_BUILD_DISABLE_EXAMPLES=1 -DLV_CONF_BUILD_DISABLE_DEMOS=1 \
    && make -j4 )
fi

gcc -std=c11 -O2 -DLV_CONF_PATH="\"$W/lv_conf.h\"" \
  -I"$W" -I"$ROOT/include" -I"$ROOT/arabic" $(pkg-config --cflags freetype2) \
  "$HERE/glasses_ui.c" "$ROOT"/src/gae_*.c \
  "$W"/lvgl/build/lib/liblvgl.a \
  $(pkg-config --libs freetype2) -lpng -lm -lpthread \
  -o "$W/glasses_ui"
# One screen per process (single lv_refr_now each) for a stable offscreen render.
echo "Rendering Even G2 Arabic UI screens:"
for i in 0 1 2 3 4 5 6 7; do GUI_OUT="$OUT" "$W/glasses_ui" "$i"; done
echo "PNGs in: $OUT"
