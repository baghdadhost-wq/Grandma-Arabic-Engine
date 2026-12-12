# Grandma Arabic Engine — v4.0 Changelog

v4.0 adds four things on top of v3.0, with every earlier version kept intact.
Arabic is an **added** language; nothing that worked before was removed or changed
in behaviour. All tests from v1–v3 still pass.

## 1. `lv_arabic` — drop-in production library (Option 3 / أولا)
A self-contained library that bundles the whole engine plus a small LVGL-facing
API, built as one static archive per target.

- `lv_arabic/lv_arabic.h`, `lv_arabic/lv_arabic.c` — thin API over the engine:
  `lv_arabic_init`, `_set_base_dir`, `_set_digits`, `_shape`, `_measure`,
  `_wrap`, `_justify`, `_version`, and (with `GAE_WITH_LVGL`) `lv_arabic_label`.
- Uses a caller-owned `gae_ctx_t`, so it is thread-safe and uses no large stack
  frames and no global state.
- `lv_arabic/build_lv_arabic.sh` builds `liblv_arabic.a` for three targets:
  - `out/desktop/`      — x86-64 (host)
  - `out/arm-linux/`    — ARM Linux (armhf)
  - `out/arm-cortex-m/` — bare-metal Cortex-M4 (soft-float)
- `lv_arabic/tests/test_lv_arabic.c` — 6 checks; **PASS on desktop and on ARM**
  (linked static, run under `qemu-arm-static`).
- `lv_arabic/INTEGRATION_GUIDE.md` — full drop-in guide (LVGL config, API table,
  fonts, threading, memory).
- `gae_lvgl.c` rewritten to use the context API (LVGL 9.3 Context style);
  the old convenience wrappers stay for single-thread callers.

## 2. Engine expansion (Option 4 / ثانيا)
- **Arabic-Indic digits** — `gae_map_digits` + `gae_digit_mode_t`
  (keep / Arabic-Indic ٠١٢ / Extended Arabic-Indic ۰۱۲ / Western 012).
  Safe for in-place mapping. (`src/gae_digits.c`)
- **Pixel-based word wrap** — `gae_wrap_px` breaks logical text to fit a pixel
  width using real font metrics; hard-breaks over-long words. (`src/gae_justify.c`)
- **Kashida justification** — `gae_kashida_justify` stretches a line to a target
  width by inserting tatweel only at join-eligible gaps; never overshoots, copies
  unchanged when already wide enough or when no gap is eligible.
- **Options pipeline** — `gae_opts_t` (base dir + digit mode) and
  `gae_process_utf8_opts` run digit mapping then shaping+BiDi in one call.
- `tests/test_v4.c` — digits, options pipeline, wrap, kashida; **6/6 PASS**.

## 3. Experimental glasses UI (Option 2 / ثالثا)
LVGL 9.3 offscreen simulation of the Even G2 lens (576×288, 16-shade green),
rendered to PNG. Screens: clock, main menu, notification, language settings,
mixed Arabic/English, and a **teleprompter** (lecture display) with auto-scroll
across three frames. Resolution, palette and font match the documented lens
container. (`glasses-ui/`, screenshots in `screenshots/glasses/`)

## 4. Interactive web demo (Option 1 / رابعا)
A single self-contained HTML page driven by the **real C engine compiled to
WebAssembly** — not the browser's own Arabic support. Each visual code point is
drawn individually left-to-right by its advance (the same model LVGL uses), so
what you see is exactly what the embedded device would place on the lens.
(`web-demo/`, built with clang `--target=wasm32`, ~7.3 KB `.wasm`.)

## Tests & measurements (خامسا)
- Full desktop suite: **6/6 PASS** (`ctest`).
- `lv_arabic` suite: **PASS on desktop and ARM**.
- Measurements in `V4_MEASUREMENTS.md`.

## Security / scope (unchanged, re-affirmed)
This version is a standalone, integratable Arabic library only. No device
firmware is read, modified, emulated, bypassed or flashed; no protection is
touched. The reference repository is used read-only.
