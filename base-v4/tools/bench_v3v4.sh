#!/bin/sh
# Build bench_v3v4 against v3.0.0 (V3_DIR, an unmodified v3 tree) and against
# v4 (M55 lib from tools/build_m55.sh), run both on QEMU mps3-an547.
# Usage: tools/bench_v3v4.sh SRC_DIR V3_DIR M55_BUILD_DIR OUT_DIR
set -e
SRC=$(cd "$1" && pwd); V3=$(cd "$2" && pwd); M55=$(cd "$3" && pwd); mkdir -p "$4"; B=$(cd "$4" && pwd)
CF="-mcpu=cortex-m55 -mthumb -mfloat-abi=hard -Os -std=c99 -ffunction-sections -fdata-sections"
LD="-T$SRC/arm_target/m55/link_g2_m55.ld -nostartfiles --specs=nano.specs --specs=rdimon.specs -Wl,--gc-sections"
rm -f "$B"/libv3.a "$B"/v3_*.o
for f in utf8 tables shape bidi text lang font resource compat; do
  arm-none-eabi-gcc $CF -I"$V3/include" -I"$V3/src" -I"$V3/arabic" -c "$V3/src/gae_$f.c" -o "$B/v3_$f.o"; done
arm-none-eabi-ar rcs "$B/libv3.a" "$B"/v3_*.o
arm-none-eabi-gcc $CF -DBENCH_LIB='"v3.0.0"' -I"$V3/include" -I"$SRC/tests/v4" "$SRC/arm_target/m55/bench_v3v4.c" "$SRC/arm_target/m55/startup_m55.c" "$B/libv3.a" $LD -o "$B/bench_v3.elf"
arm-none-eabi-gcc $CF -DBENCH_LIB='"v4.0.0"' -I"$SRC/include" -I"$SRC/tests/v4" "$SRC/arm_target/m55/bench_v3v4.c" "$SRC/arm_target/m55/startup_m55.c" "$M55/lib/libgrandma_arabic.a" $LD -o "$B/bench_v4.elf"
for v in v3 v4; do
  qemu-system-arm -M mps3-an547 -nographic -semihosting-config enable=on,target=native -icount shift=5 -kernel "$B/bench_$v.elf" > "$B/run_bench_$v.txt"
done
paste "$B/run_bench_v3.txt" "$B/run_bench_v4.txt"
