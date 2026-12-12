# Grandma Arabic Engine v4.0 — Delivery

Standalone, integratable Arabic engine for resource-constrained embedded devices
(reference target: Even Realities G2, Cortex-M, LVGL 9.3). Arabic is an **added**
language. No device firmware is read, modified, emulated, bypassed or flashed.

## What's inside
- `include/`, `src/` — the engine (shaping, lam-alef, harakat, BiDi, digits,
  pixel wrap, kashida).
- `lv_arabic/` — drop-in library + `liblv_arabic.a` for desktop / ARM Linux /
  Cortex-M (`out/`), integration guide, tests.
- `lvgl/` — LVGL 9.3 glue (context API).
- `glasses-ui/` — LVGL simulation of the G2 lens; see `screenshots/glasses/`.
- `web-demo/` — the engine compiled to WebAssembly, drawn glyph-by-glyph.
- `tests/` — engine tests. Docs: `CHANGES_v4.md`, `V4_MEASUREMENTS.md`,
  `EVEN_G2_SDK_BITMAP_PATH.md` (how real Arabic reaches the glasses, legitimately).

## Live interactive demo
https://claude.ai/artifact/7jE8fXqKhgKTzS4oB9MrgA
(runs the real C engine in your browser via WebAssembly; private to the owner —
share it from the artifact page if you want others to open it.)

## Build & test
```sh
# engine + all tests (desktop)
mkdir build && cd build && cmake .. && make && ctest --output-on-failure

# lv_arabic library for all 3 targets + its tests
cd lv_arabic && bash build_lv_arabic.sh

# web demo (regenerate the self-contained page)
cd web-demo && bash build_wasm.sh        # needs clang with wasm32

# glasses UI screenshots
cd glasses-ui && bash build_glasses_ui.sh
```

## Measured (this build)
- Cortex-M code: ~6.6 KB `.text`. Context: 10,240 B (one per task, no heap).
- Throughput: 4.30 µs per full shape+BiDi call (x86-64 -O2).
- Tests: desktop 6/6 PASS; lv_arabic PASS on desktop and ARM (qemu).
