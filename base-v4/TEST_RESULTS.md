# TEST_RESULTS — v4.0.0

Each tier is separate: passing on one tier does not prove another. "Not run" means not run; it is never counted as a pass.

| Tier | Where | Result | Logs |
|---|---|---|---|
| Desktop | x86-64 Linux, GCC 13, Release | 12/12 ctest suites pass | reports/v4/host_ctest.txt |
| Desktop + sanitizers | ASan + UBSan, Debug | 12/12 pass | (re-run with `-DGAE_SANITIZE=ON`) |
| Desktop + Valgrind | memcheck on 8 test binaries | 0 errors, 0 bytes in use at exit | reports/v4/valgrind.txt |
| Desktop + TSan | GCC TSan on the 3 threaded tests | 0 warnings | reports/v4/tsan.txt |
| Static analysis | cppcheck (warning, performance, portability) | clean | reports/v4/cppcheck.txt |
| ARM Linux | arm-linux-gnueabihf, run under qemu-arm | 12/12 ctest suites pass | rebuild with toolchain-arm-linux-gnueabihf.cmake |
| Bare-metal Cortex-M55 | QEMU mps3-an547, memory capped to G2 sizes | all pass (below) | reports/v4/demo_run.txt, run_*.txt, lvgl_m55_run.txt |
| LVGL integration | LVGL 9.3.0 software renderer, desktop and M55 | 13 frames; M55 frames byte-identical to desktop (CRC-32) | screenshots/v4/lvgl_demo_report.txt, reports/v4/lvgl_m55_run.txt |
| Renode 1.17.0 | generic Cortex-M55 board with G2 memory sizes (arm_target/renode/g2_m55.repl), UART output | demo PASS (21/21 golden), unit tests 86/46/135 pass, LVGL demo 13/13 frames identical to desktop | reports/v4/renode_*.txt |
| Physical G2 | — | **not run** (no device; no flashing by rule) | — |

## Official Unicode 15.1 test files (0 failures everywhere)
| File | Desktop | ARM Linux | Cortex-M55 |
|---|---|---|---|
| BidiTest.txt | 770,241 / 770,241 | pass | 770,241 / 770,241 |
| BidiCharacterTest.txt | 91,707 / 91,707 | pass | 91,707 / 91,707 |
| LineBreakTest.txt | 10,274 / 10,274 | pass | 10,274 / 10,274 |
| GraphemeBreakTest.txt | 1,187 / 1,187 | pass | 1,187 / 1,187 |
| WordBreakTest.txt | 1,826 / 1,826 | pass | 1,826 / 1,826 |

LineBreakTest uses the LB25 "example 7" tailoring that the test file itself assumes (documented in KNOWN_LIMITATIONS.md).

## Project test suites
| Suite | Checks | What it covers |
|---|---|---|
| gae_tests (v3 suite, kept) | 33 | v3 API behaviour through the v4 engine |
| gae_test_edge (v3, kept) | 21 | edge cases; two expectations updated to UAX #9 (see below) |
| gae_test_realfont, gae_test_threads, gae_test_ctx (v3) | pass | real advances; 8×20,000 threaded ops; 4×20,000 ctx ops |
| test_v4_core | 86 | strict/lossy UTF-8 (overlong, surrogate, truncated, > U+10FFFF), shaping forms, lam-alef (4 kinds), Allah ligature, harakat, tanween, ZWJ/ZWNJ, BiDi levels/HL1, all 14 required sentences, nested brackets «[()]», digits (Arabic-Indic, Persian, Western), isolates, breaks, emoji ZWJ grapheme, tiny arena, over-capacity, small output buffer, canary (no stray writes), NULL arguments, empty string |
| test_v4_layout | 135 | every glyph inside its box; pixel-overlap checker (no two glyphs collide except joined neighbours); marks above/below their base; emoji drawn as 2 boxes; long text wraps; chunking covers every code point; emergency break; alignment; L8/L4/L1; clipping reported; nothing written past the surface |
| test_v4_i18n | 46 | add-never-replaces, save/load with CRC, corrupt blob rejected, string fallback, notification queue (overflow, sanitising invalid UTF-8, removal), time/date formats, range and leap-year checks |
| test_v4_threads | 15 | 8 threads × 2,000 runs of text + render, one engine per thread, 0 mismatches |
| example_integration | 1 | the code example of INTEGRATION_REQUIREMENTS.md, compiled and run |

## The 14 required sentences
All 14 pass in test_v4_core (visual order checked), in test_v4_layout (drawn without clipping or collision) and in the M55
self-test (21 texts: the 14 sentences plus basmala with full harakat, tanween, nested brackets, emoji, لا إله إلا الله,
ZWNJ/ZWJ and a 3-paragraph text; visual string and 24 px render byte-identical to the desktop).

Two behaviours follow the Unicode algorithm and differ from v3:
- `85%` inside an Arabic sentence is displayed as `%85` (rule W2 turns the digits into Arabic numbers, so `%` is placed to their
  left). This is what browsers and other UBA implementations show. Text that must read `85%` can wrap the number in
  LRI…PDI (tested).
- `07:30 AM` inside an Arabic sentence shows `AM` to the left of `07:30`, which reads correctly right-to-left.

## Cortex-M55 bare-metal results (QEMU mps3-an547)
- grandma_arabic_demo: self-test 21/21 identical to desktop golden data; RESULT: PASS.
- test_v4_core 86/0, test_v4_i18n 46/0, test_v4_layout 135/0.
- Official Unicode files: table above.
- grandma_arabic_lvgl_demo: 13/13 frames identical to the desktop screenshots (CRC-32 per frame).
- Renode 1.17.0 runs the same programs (UART instead of semihosting) with the same results; instruction counts agree with
  QEMU within a few instructions per sentence. The conformance runners read the official files through semihosting
  file access, which the Renode board does not provide, so they ran on QEMU only.

## v3 → v4 output differences on the same API (bench_v3v4)
11 of 14 sentences give identical output from `gae_process_utf8()` in v3 and v4. Sentences 6, 8 and 13 differ because of the
two UAX #9 behaviours above (reports/v4/run_bench_v3.txt, run_bench_v4.txt).

## Clean-package verification
The source package was made with `git archive`, zipped, extracted into a new empty folder, and rebuilt and re-tested
from there with one command:

```
UCD_DIR=/usr/share/unicode LVGL_DIR=<lvgl-9.3.0> RENODE=<renode 1.17.0> tools/build_all.sh <extracted> <out>
```

| Tier | Result |
|---|---|
| LVGL 9.3.0 desktop build | PASS |
| Desktop build, 0 compiler warnings | PASS |
| Desktop tests (ctest) | 12/12 pass, including the official Unicode files |
| LVGL demo: 13 screens, byte-identical to `screenshots/v4/*.png` | PASS |
| ASan + UBSan build and tests | 12/12 pass |
| ARM Linux (arm-linux-gnueabihf, qemu-arm) build and tests | 12/12 pass |
| Cortex-M55 build (engine, demo, tests, conformance, LVGL demo) | PASS, 0 warnings |
| Cortex-M55 on QEMU mps3-an547 | demo 21/21, test_v4_core 86/0, test_v4_i18n 46/0, test_v4_layout 135/0, BidiTest 770,241/0, BidiCharacterTest 91,707/0, LineBreakTest 10,274/0, GraphemeBreakTest 1,187/0, WordBreakTest 1,826/0, LVGL 13/13 frames equal to desktop; both demos loaded from their `.bin` images give output identical to the ELF |
| Same images on Renode 1.17.0 | demo PASS, 86/0, 46/0, 135/0, LVGL 13/13 frames equal to desktop |

The whole run took about 1 minute on the build machine. Not run in this verification: Valgrind, TSan and cppcheck
(their earlier results are in reports/v4/), and anything on a physical G2.

The SHA-256 of the delivered zip, and of each file in its `dist/` folder, is listed next to the zip in
`Grandma-Arabic-Engine-v4.0.zip.sha256` and in `dist/SHA256SUMS` (a zip cannot contain its own hash).
