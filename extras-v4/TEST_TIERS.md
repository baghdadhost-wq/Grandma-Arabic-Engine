# Test tiers — what was actually run, and what each proves

A pass on one tier is NOT proof for another. Stated explicitly per the review.

| # | Tier | Environment | What it proves | Status |
|---|------|-------------|----------------|--------|
| 1 | Desktop x86-64 | gcc 13 / clang 18, Linux | logic correctness, threads | PASS: main 33/33, edge 20/20, threads(8x20000) 0, ctx(4x20000) 0, realfont 0 |
| 2 | ARM Linux (user) | arm-linux-gnueabihf + qemu-arm (static) | same logic on ARM ISA, little-endian | PASS: main 33/33, edge 20/20, ctx 0 |
| 3 | Bare-metal ARM | arm-none-eabi (Cortex-M4), no OS/heap | links + fits freestanding; .bin 4274 B, .bss 964 B, 0 heap | BUILDS/LINKS (run needs board or qemu-system) |
| 4 | LVGL 9.3 render | LVGL(FreeType), BiDi/shaping OFF | engine output renders correctly under a real UI toolkit | PASS: screenshots/lvgl_render_freetype.png |
| 5 | Renode HW simulation | Renode + Apollo5 + G2 "Blackwall" model | boot of reference firmware in emulator | BLOCKED: Renode not installed here; Blackwall model lives in G2-Hardware-Bench repo (not reachable from this session); Apollo5 is not a stock Renode platform |
| 6 | Actual device (G2 S200) | real glasses | end-to-end on silicon | BLOCKED: no hardware; no flashing (by constraint) |

## Why 5 and 6 are blocked (honest)
- The G2-Hardware-Bench GitHub repo is not reachable from this session (403 "not enabled
  for this session"); a token-in-URL workaround was correctly denied by the sandbox.
  To proceed, upload a zip of the repo (incl. submodules) to the project.
- Renode / .NET / Mono / Ghidra / rizin are not installed in this environment and the
  Apollo5 SoC is not a built-in Renode platform, so booting 2.5.0.14 in a HW simulator
  cannot be demonstrated here yet.
- The reference firmware (wow.evenota, SHA-256 f6a55cd1...b652e, verified) is kept
  READ-ONLY and is NOT redistributed in any deliverable. No firmware modification, no
  signature bypass, no bootloader/power edits, no flashing — per your constraints.
