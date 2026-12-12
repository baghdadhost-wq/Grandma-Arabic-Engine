#!/bin/sh
# Build libgrandma_arabic.a for Cortex-M55 and link the bare-metal images:
#   grandma_arabic_demo.elf/.bin (self-test + measurements) and on-target unit tests.
#   with LVGL_DIR=<lvgl-9.3.0 source> set: also LVGL 9.3 for Cortex-M55 and
#   grandma_arabic_lvgl_demo.elf/.bin (the desktop LVGL demo, bare metal).
# Usage: [LVGL_DIR=...] tools/build_m55.sh SRC_DIR BUILD_DIR
set -e
SRC=$(cd "$1" && pwd); OUT=$2
mkdir -p "$OUT"; OUT=$(cd "$OUT" && pwd)
cmake -S "$SRC" -B "$OUT/lib" -DCMAKE_TOOLCHAIN_FILE="$SRC/toolchain-cortex-m55.cmake" \
      -DCMAKE_BUILD_TYPE=MinSizeRel -DGAE_BUILD_TESTS=OFF > "$OUT/cmake.log"
cmake --build "$OUT/lib" -j8 > "$OUT/build.log"
CF="-mcpu=cortex-m55 -mthumb -mfloat-abi=hard -Os -std=c99 -Wall -Wextra -ffunction-sections -fdata-sections -fstack-usage"
INC="-I$SRC/include -I$SRC/src -I$SRC/fonts -I$SRC/tests/v4"
LD="-T$SRC/arm_target/m55/link_g2_m55.ld -nostartfiles --specs=nano.specs --specs=rdimon.specs -Wl,--gc-sections -Wl,--print-memory-usage"
# Raw images: the G2 model has two load regions far apart (ITCM at 0x00000000 for the vector
# table and code, MRAM at 0x28000000 for read-only data and the .data initial values), so a single
# objcopy -O binary would be ~670 MB of zero fill. Each program gets:
#   NAME.bin       ITCM image, load at 0x00000000 (vector table first)
#   NAME_mram.bin  MRAM image, load at 0x28000000
#   NAME.hex       both regions with their addresses (Intel HEX)
mkbin(){ e="$OUT/$1.elf"
  arm-none-eabi-objcopy -O binary -j .isr_vector -j .text -j .ARM.exidx "$e" "$OUT/$1.bin"
  arm-none-eabi-objcopy -O binary -j .rodata -j .data "$e" "$OUT/$1_mram.bin"
  arm-none-eabi-objcopy -O ihex "$e" "$OUT/$1.hex"
  extra=$(arm-none-eabi-objdump -h "$e" | awk '/^ +[0-9]+ /{n=$2; getline; if ($0 ~ /LOAD/) print n}' \
          | grep -vxE '\.isr_vector|\.text|\.ARM\.exidx|\.rodata|\.data' || true)
  [ -z "$extra" ] || { echo "mkbin: $1 has loadable sections not in the raw images: $extra"; exit 1; }
}
link(){ # name sources...
  n=$1; shift
  arm-none-eabi-gcc $CF $INC "$@" "$SRC/arm_target/m55/startup_m55.c" "$OUT/lib/libgrandma_arabic.a" $LD -Wl,-Map,"$OUT/$n.map" -o "$OUT/$n.elf" > "$OUT/$n.memusage.txt" 2>&1 || { cat "$OUT/$n.memusage.txt"; exit 1; }
  mkbin "$n"
}
link grandma_arabic_demo "$SRC/arm_target/m55/demo_m55.c" -u _printf_float
for t in test_v4_core test_v4_i18n test_v4_layout; do link $t "$SRC/tests/v4/$t.c"; done
for c in test_bidi_conformance test_break_conformance; do
  link $c -Dmain=gae_prog_main "$SRC/tests/conformance/$c.c" "$SRC/arm_target/m55/m55_args.c"
done
if [ -n "$LVGL_DIR" ]; then
  cmake -S "$LVGL_DIR" -B "$OUT/lvgl" -DCMAKE_TOOLCHAIN_FILE="$SRC/toolchain-cortex-m55.cmake" -DCMAKE_BUILD_TYPE=MinSizeRel \
        -DLV_BUILD_CONF_PATH="$SRC/lvgl-demo/lv_conf.h" -DCONFIG_LV_BUILD_DEMOS=OFF -DCONFIG_LV_BUILD_EXAMPLES=OFF \
        -DCONFIG_LV_USE_THORVG_INTERNAL=OFF > "$OUT/lvgl.cmake.log"
  cmake --build "$OUT/lvgl" -j8 > "$OUT/lvgl.build.log"
  arm-none-eabi-gcc $CF -DGAE_DEMO_M55 -DGAE_WITH_LVGL -DLV_CONF_INCLUDE_SIMPLE -I"$SRC/lvgl-demo" -I"$LVGL_DIR" $INC -I"$SRC/lvgl" \
      "$SRC/lvgl-demo/demo_main.c" "$SRC/lvgl-demo/demo_screens.c" "$SRC/lvgl/gae_lvgl.c" "$SRC/arm_target/m55/startup_m55.c" \
      "$OUT/lvgl/lib/liblvgl.a" "$OUT/lib/libgrandma_arabic.a" $LD -u _printf_float -Wl,-Map,"$OUT/grandma_arabic_lvgl_demo.map" \
      -o "$OUT/grandma_arabic_lvgl_demo.elf" > "$OUT/grandma_arabic_lvgl_demo.memusage.txt" 2>&1 || { cat "$OUT/grandma_arabic_lvgl_demo.memusage.txt"; exit 1; }
  mkbin grandma_arabic_lvgl_demo
fi
# Renode variants: same code, output on a CMSDK UART instead of semihosting (no file access,
# so the Unicode conformance runners, which read the official test files, stay QEMU-only).
RLD="-T$SRC/arm_target/m55/link_g2_m55.ld -nostartfiles --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections -Wl,--print-memory-usage"
rlink(){ n=$1; shift
  arm-none-eabi-gcc $CF -DGAE_UART_OUT $INC "$@" "$SRC/arm_target/m55/startup_m55.c" $RLD -o "$OUT/${n}_renode.elf" > "$OUT/${n}_renode.memusage.txt" 2>&1 || { cat "$OUT/${n}_renode.memusage.txt"; exit 1; }; }
rlink grandma_arabic_demo "$SRC/arm_target/m55/demo_m55.c" "$OUT/lib/libgrandma_arabic.a" -u _printf_float
for t in test_v4_core test_v4_i18n test_v4_layout; do rlink $t "$SRC/tests/v4/$t.c" "$OUT/lib/libgrandma_arabic.a"; done
if [ -n "$LVGL_DIR" ]; then
  rlink grandma_arabic_lvgl_demo -DGAE_DEMO_M55 -DGAE_WITH_LVGL -DLV_CONF_INCLUDE_SIMPLE -I"$SRC/lvgl-demo" -I"$LVGL_DIR" -I"$SRC/lvgl" \
      "$SRC/lvgl-demo/demo_main.c" "$SRC/lvgl-demo/demo_screens.c" "$SRC/lvgl/gae_lvgl.c" "$OUT/lvgl/lib/liblvgl.a" "$OUT/lib/libgrandma_arabic.a" -u _printf_float
fi
arm-none-eabi-size "$OUT"/*.elf "$OUT/lib/libgrandma_arabic.a" > "$OUT/size.txt"
echo "built in $OUT"
