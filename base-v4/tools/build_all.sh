#!/bin/sh
# One command for every build and test tier of Grandma Arabic Engine v4.
# Usage: UCD_DIR=/usr/share/unicode [LVGL_DIR=/path/lvgl-9.3.0] [RENODE=/path/renode] \
#        tools/build_all.sh SRC_DIR OUT_DIR
# Tiers: desktop (+ LVGL demo and screenshot comparison), ARM Linux (qemu-arm),
# Cortex-M55 bare metal (QEMU mps3-an547), Renode (if RENODE is set).
# Writes OUT_DIR/summary.txt and OUT_DIR/dist (libraries, headers, ELF/BIN, SHA256SUMS).
set -u
SRC=$(cd "$1" && pwd); mkdir -p "$2"; OUT=$(cd "$2" && pwd)
UCD=${UCD_DIR:-/usr/share/unicode}; LV=${LVGL_DIR:-}; RN=${RENODE:-}
S="$OUT/summary.txt"; : > "$S"; fail=0
say(){ echo "$*" | tee -a "$S"; }
step(){ name=$1; shift; if "$@" > "$OUT/$name.log" 2>&1; then say "PASS  $name"; else say "FAIL  $name (see $name.log)"; fail=1; fi; }
J=$(nproc 2>/dev/null || echo 4)

if [ -n "$LV" ]; then
  step lvgl_host sh -c "cmake -S '$LV' -B '$OUT/lvgl-host' -DCMAKE_BUILD_TYPE=Release -DLV_BUILD_CONF_PATH='$SRC/lvgl-demo/lv_conf.h' \
       -DCONFIG_LV_BUILD_DEMOS=OFF -DCONFIG_LV_BUILD_EXAMPLES=OFF -DCONFIG_LV_USE_THORVG_INTERNAL=OFF && cmake --build '$OUT/lvgl-host' -j$J"
  LVOPT="-DGAE_LVGL_DIR=$LV -DGAE_LVGL_LIB=$OUT/lvgl-host/lib/liblvgl.a"
else LVOPT=""; fi

step desktop_build sh -c "cmake -S '$SRC' -B '$OUT/host' -DCMAKE_BUILD_TYPE=Release -DGAE_UCD_DIR='$UCD' $LVOPT && cmake --build '$OUT/host' -j$J"
step desktop_tests ctest --test-dir "$OUT/host" --output-on-failure
if [ -n "$LV" ]; then
  mkdir -p "$OUT/screens"
  step lvgl_demo "$OUT/host/gae_lvgl_demo" "$OUT/screens"
  step screenshots_equal sh -c "for f in '$SRC'/screenshots/v4/*.png; do cmp \"\$f\" '$OUT/screens'/\$(basename \"\$f\") || exit 1; done"
fi
step sanitizers_build sh -c "cmake -S '$SRC' -B '$OUT/asan' -DCMAKE_BUILD_TYPE=Debug -DGAE_SANITIZE=ON -DGAE_UCD_DIR='$UCD' && cmake --build '$OUT/asan' -j$J"
step sanitizers_tests ctest --test-dir "$OUT/asan" --output-on-failure
step armlinux_build sh -c "cmake -S '$SRC' -B '$OUT/armlinux' -DCMAKE_TOOLCHAIN_FILE='$SRC/toolchain-arm-linux-gnueabihf.cmake' -DCMAKE_BUILD_TYPE=Release -DGAE_UCD_DIR='$UCD' && cmake --build '$OUT/armlinux' -j$J"
step armlinux_tests ctest --test-dir "$OUT/armlinux" --output-on-failure
step m55_build env LVGL_DIR="$LV" "$SRC/tools/build_m55.sh" "$SRC" "$OUT/m55"
HR=""; [ -n "$LV" ] && HR="$OUT/screens/lvgl_demo_report.txt"
step m55_qemu_tests "$SRC/tools/run_m55.sh" "$OUT/m55" "$UCD" $HR
[ -n "$RN" ] && step renode_tests env RENODE="$RN" "$SRC/tools/run_renode.sh" "$SRC" "$OUT/m55" $HR

D="$OUT/dist"; rm -rf "$D"; mkdir -p "$D/desktop-x86_64" "$D/arm-linux-gnueabihf" "$D/cortex-m55" "$D/include"
cp "$OUT/host/libgrandma_arabic.a" "$D/desktop-x86_64/" 2>/dev/null
cp "$OUT/armlinux/libgrandma_arabic.a" "$D/arm-linux-gnueabihf/" 2>/dev/null
cp "$OUT/m55/lib/libgrandma_arabic.a" "$D/cortex-m55/" 2>/dev/null
for n in grandma_arabic_demo grandma_arabic_lvgl_demo; do
  for x in .elf .bin _mram.bin .hex; do cp "$OUT/m55/$n$x" "$D/cortex-m55/" 2>/dev/null; done
done
[ -f "$D/cortex-m55/grandma_arabic_lvgl_demo.elf" ] && [ -f "$LV/LICENCE.txt" ] && cp "$LV/LICENCE.txt" "$D/cortex-m55/LVGL-9.3.0-LICENCE.txt"
cp "$SRC/fonts/OFL.txt" "$D/OFL-fonts.txt"
cp "$SRC/tools/dist_README.txt" "$D/README.txt"
cp "$SRC"/include/*.h "$SRC/fonts/gae_fonts.h" "$SRC/lvgl/gae_lvgl.h" "$D/include/"
cp "$SRC/include/grandma_arabic.h" "$D/"
(cd "$D" && find . -type f ! -name SHA256SUMS | sort | xargs sha256sum > SHA256SUMS)
say "dist: $D"
[ $fail -eq 0 ] && say "ALL TIERS PASSED" || say "SOME TIERS FAILED"
exit $fail
