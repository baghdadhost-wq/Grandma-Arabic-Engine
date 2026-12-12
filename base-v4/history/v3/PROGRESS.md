# PROGRESS — v2.0

v1.0: complete (engine built, tested desktop+ARM, packaged).
v2.0: independent-review fixes applied and verified (see CHANGES_v2.md):
  1 percent-with-number, 2 bracket mirroring (L4), 3 harakat attached (cluster
  reorder), 4 real per-glyph font metrics, 5 buffer-bounds checks, 6 reentrant/
  thread-safe wrappers. New arabic_* API. 4 new sentences. Real GUI screenshots.
Tests: desktop main 33/33 + edge 20/20 + threads(8x20000) 0 err; ARM(qemu) 33+20.
ARM size: ~4.1 KB .text, ~0.9 KB .bss, 0 heap.

BLOCKED (documented, not faked): G2-Hardware-Bench repo unreachable here; no
emulator toolchain/device → emulator study/boot-test/hardware audit pending.
See HARDWARE_AUDIT.md, G2_HARDWARE_BENCH_COMPATIBILITY.md, REMAINING_TASKS.md.

Boundary held: original software only; firmware read-only (SHA verified), not
redistributed; no signature bypass; no bootloader/power changes; no flashing.
