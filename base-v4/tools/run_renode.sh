#!/bin/sh
# Run the *_renode.elf images from tools/build_m55.sh on Renode (generic Cortex-M55
# board arm_target/renode/g2_m55.repl, G2 memory sizes). Output: BUILD_DIR/renode_<name>.txt
# Usage: RENODE=/path/to/renode tools/run_renode.sh SRC_DIR BUILD_DIR [HOST_LVGL_REPORT]
SRC=$(cd "$1" && pwd); B=$(cd "$2" && pwd); HR=$3; R=${RENODE:-renode}; rc=0
run(){ n=$1; o="$B/renode_$n.txt"; rm -f "$o"
  cat > "$B/renode_$n.resc" <<EOT
mach create "g2m55"
machine LoadPlatformDescription @$SRC/arm_target/renode/g2_m55.repl
sysbus LoadELF @$B/${n}_renode.elf
uart0 CreateFileBackend @$o true
start
EOT
  f="$B/renode_$n.fifo"; rm -f "$f"; mkfifo "$f"
  timeout 3600 "$R" --disable-gui --console -e "include @$B/renode_$n.resc" < "$f" > "$B/renode_$n.log" 2>&1 &
  pid=$!; exec 3>"$f"          # keep the console's stdin open while the guest runs
  i=0; while [ $i -lt 3600 ]; do sleep 2; i=$((i + 2)); grep -q '\[exit' "$o" 2>/dev/null && break; done
  echo quit >&3; exec 3>&-; sleep 2; kill $pid 2>/dev/null; wait $pid 2>/dev/null; rm -f "$f"
  code=$(grep -o '\[exit *[0-9]*\]' "$o" | grep -o '[0-9][0-9]*'); echo "$n: exit ${code:-none} | $(grep -v '^\[exit' "$o" | grep -v '^$' | tail -1)"
  [ "${code:-1}" -eq 0 ] 2>/dev/null || rc=1; }
for n in grandma_arabic_demo test_v4_core test_v4_i18n test_v4_layout; do run $n; done
if [ -f "$B/grandma_arabic_lvgl_demo_renode.elf" ]; then
  run grandma_arabic_lvgl_demo
  if [ -n "$HR" ]; then
    grep -o 'png .*crc32 [0-9a-f]*' "$HR" | sed 's/png .*crc32/png/' > "$B/crc_host.txt"
    grep -o 'png .*crc32 [0-9a-f]*' "$B/renode_grandma_arabic_lvgl_demo.txt" | sed 's/png .*crc32/png/' > "$B/crc_renode.txt"
    if diff "$B/crc_host.txt" "$B/crc_renode.txt" > /dev/null; then echo "LVGL frames: Renode == host ($(wc -l < "$B/crc_renode.txt") frames)"; else echo "LVGL frames DIFFER"; rc=1; fi
  fi
fi
exit $rc
