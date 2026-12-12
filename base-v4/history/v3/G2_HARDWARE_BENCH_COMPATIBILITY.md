# G2_HARDWARE_BENCH_COMPATIBILITY

Target bench: `baghdadhost-wq/G2-Hardware-Bench` (Renode + "Blackwall" model).

## Status: NOT INTEGRATED IN THIS SESSION — repo unreachable + no emulator
- `git clone` and the GitHub API both report the repo is **not enabled for this
  session** (no access, and no `add_repo`/attach tool is available here).
- The emulator stack is **absent**: Renode, .NET/mono, Ghidra, rizin,
  qemu-system-arm — none installed; Apollo5 is not a stock Renode platform.

Because of this, the bench's files (README, HANDOFF, bench.py, test_bench.py,
firmware/build_arabic_ui.py, dashboard-runs.json, the Blackwall model, Renode
scripts) could not be read or run. No claims are made about them.

## How GAE will plug into the bench (design, ready to apply once unblocked)
- GAE is engine-only and OS/firmware-independent; it compiles for Cortex-M with
  arm-none-eabi (already proven here) and links as `libgrandma_arabic.a`.
- The bench would call `arabic_shape()`/`arabic_render()` to get visual-order
  text, then the firmware's existing draw path (custom Ambiq renderer / LVGL)
  draws it with `LV_USE_BIDI 0` and an Arabic-glyph font.
- GAE respects the real hardware budget (code ~4 KB, bss ~0.9 KB, tunable
  scratch). It never widens hardware specs to pass a test.

## To unblock
Enable this session's GitHub access to the repo, or upload the repo/zip to the
project. Then: read the bench, run `test_bench.py`, build GAE for the bench's
target, and run the engine's tests inside the emulator.
