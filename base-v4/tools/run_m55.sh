#!/bin/sh
# Run every image built by tools/build_m55.sh on QEMU mps3-an547 (Cortex-M55).
# Memory is limited by the link script to the G2 model sizes; -icount makes
# SysTick count executed instructions (reported as instructions, NOT cycles).
# Usage: tools/run_m55.sh BUILD_DIR UCD_DIR [HOST_LVGL_REPORT]
set -e
B=$(cd "$1" && pwd); U=$(cd "$2" && pwd); HR=$3; rc=0
q(){ timeout 3600 qemu-system-arm -M mps3-an547 -nographic -icount shift=5 \
       -semihosting-config enable=on,target=native"$2" -kernel "$B/$1.elf"; }
q grandma_arabic_demo ""          > "$B/demo_run.txt"        || rc=1; tail -1 "$B/demo_run.txt"
# The same programs loaded from the raw .bin images instead of the ELF: output must be identical.
qb(){ timeout 3600 qemu-system-arm -M mps3-an547 -nographic -icount shift=5 -semihosting-config enable=on,target=native \
       -device loader,file="$B/$1.bin",addr=0x00000000 -device loader,file="$B/$1_mram.bin",addr=0x28000000; }
binchk(){ qb $1 > "$B/$1_from_bin.txt" || rc=1
  if cmp -s "$B/$2" "$B/$1_from_bin.txt"; then echo "$1: .bin images give the same output as the ELF"; else echo "$1: .bin output DIFFERS"; rc=1; fi; }
binchk grandma_arabic_demo demo_run.txt
for t in test_v4_core test_v4_i18n test_v4_layout; do q $t "" > "$B/run_$t.txt" || rc=1; tail -1 "$B/run_$t.txt"; done
q test_bidi_conformance ",arg=test_bidi_conformance,arg=$U/BidiTest.txt,arg=$U/BidiCharacterTest.txt" > "$B/run_bidi.txt" || rc=1; tail -3 "$B/run_bidi.txt"
q test_break_conformance ",arg=test_break_conformance,arg=$U/auxiliary/LineBreakTest.txt,arg=$U/auxiliary/GraphemeBreakTest.txt,arg=$U/auxiliary/WordBreakTest.txt" > "$B/run_break.txt" || rc=1; tail -3 "$B/run_break.txt"
if [ -f "$B/grandma_arabic_lvgl_demo.elf" ]; then
  q grandma_arabic_lvgl_demo "" > "$B/lvgl_run.txt" || rc=1; tail -1 "$B/lvgl_run.txt"
  binchk grandma_arabic_lvgl_demo lvgl_run.txt
  if [ -n "$HR" ]; then
    grep -o 'png .*crc32 [0-9a-f]*' "$HR" | sed 's/png .*crc32/png/' > "$B/crc_host.txt"
    grep -o 'png .*crc32 [0-9a-f]*' "$B/lvgl_run.txt" | sed 's/png .*crc32/png/' > "$B/crc_m55.txt"
    if diff "$B/crc_host.txt" "$B/crc_m55.txt" > /dev/null; then echo "LVGL frames: M55 == host ($(wc -l < "$B/crc_m55.txt") frames)"; else echo "LVGL frames DIFFER"; rc=1; fi
  fi
fi
exit $rc
