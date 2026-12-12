#!/usr/bin/env bash
# Build liblv_arabic.a for three targets: desktop (host gcc), ARM Linux
# (arm-linux-gnueabihf), and bare-metal Cortex-M4 (arm-none-eabi).
# Output: ./out/<target>/liblv_arabic.a
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
OUT="$HERE/out"
INC="-I$ROOT/include -I$ROOT/arabic -I$ROOT/lvgl -I$HERE"
SRCS="
  $ROOT/src/gae_utf8.c $ROOT/src/gae_tables.c $ROOT/src/gae_shape.c
  $ROOT/src/gae_bidi.c $ROOT/src/gae_text.c  $ROOT/src/gae_lang.c
  $ROOT/src/gae_font.c $ROOT/src/gae_resource.c $ROOT/src/gae_compat.c
  $ROOT/src/gae_digits.c $ROOT/src/gae_justify.c
  $ROOT/lvgl/gae_lvgl.c $HERE/lv_arabic.c
"
CFLAGS_COMMON="-std=c99 -Os -Wall -Wextra -ffunction-sections -fdata-sections"

build() {  # name  compiler  extra_cflags  ar
  local name="$1" cc="$2" extra="$3" ar="$4"
  if ! command -v "$cc" >/dev/null 2>&1; then echo "SKIP $name ($cc not found)"; return; fi
  local dir="$OUT/$name"; rm -rf "$dir"; mkdir -p "$dir"
  local objs=""
  for s in $SRCS; do
    local o="$dir/$(basename "${s%.c}").o"
    "$cc" $CFLAGS_COMMON $extra $INC -c "$s" -o "$o"
    objs="$objs $o"
  done
  "$ar" rcs "$dir/liblv_arabic.a" $objs
  echo "OK  $name -> $dir/liblv_arabic.a ($(wc -c <"$dir/liblv_arabic.a") bytes)"
}

build desktop      gcc                     ""                                          ar
build arm-linux    arm-linux-gnueabihf-gcc ""                                          arm-linux-gnueabihf-ar
build arm-cortex-m arm-none-eabi-gcc       "-mcpu=cortex-m4 -mthumb -mfloat-abi=soft"   arm-none-eabi-ar
