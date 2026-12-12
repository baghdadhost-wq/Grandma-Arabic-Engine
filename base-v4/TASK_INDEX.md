# TASK_INDEX — where each part of the request lives

| Request | Code | Tests | Document |
|---|---|---|---|
| Review of v3 and its ten open notes | — | v3 suites re-run | PROGRESS.md (stage 1) |
| UTF-8 | src/gae_utf8.c | test_v4_core | — |
| Unicode data 15.1 | src/gae_ucd.c, src/gae_ucd_data.h, tools/gen_ucd_tables.py | conformance | BUILD_INSTRUCTIONS.md |
| BiDi UAX #9 | src/gae_bidi.c | tests/conformance/test_bidi_conformance.c | TEST_RESULTS.md |
| Line/grapheme/word breaks | src/gae_breaks.c | tests/conformance/test_break_conformance.c | TEST_RESULTS.md |
| Shaping, lam-alef, marks, ZWJ/ZWNJ, digits | src/gae_engine.c | test_v4_core | KNOWN_LIMITATIONS.md |
| Fonts | fonts/, src/gae_bfont.c, tools/gen_font.py, tools/gen_all_fonts.sh | test_v4_layout | MEMORY_USAGE.md |
| Layout, wrapping, alignment, long text, scrolling | src/gae_layout.c | test_v4_layout | INTEGRATION_REQUIREMENTS.md |
| Rendering | src/gae_render.c | test_v4_layout, golden | — |
| Languages, persistence, strings, notifications, date/time | src/gae_i18n.c, include/gae_i18n.h | test_v4_i18n | INTEGRATION_REQUIREMENTS.md |
| v3 API kept | src/gae_legacy.c, gae_lang.c, gae_font.c, gae_resource.c, gae_compat.c; include/gae.h, grandma_arabic.h | gae_tests, gae_test_edge, realfont, threads, ctx | CHANGELOG.md |
| LVGL 9.3 | lvgl/gae_lvgl.c/.h, lvgl-demo/ | LVGL demo + CRC comparison | LVGL_COMPATIBILITY.md |
| Screenshots | screenshots/v4/ | — | LVGL_COMPATIBILITY.md |
| Cortex-M55 bare metal | arm_target/m55/, toolchain-cortex-m55.cmake, tools/build_m55.sh, tools/run_m55.sh | demo self-test, on-target tests | ARM_COMPATIBILITY.md |
| Renode | arm_target/renode/g2_m55.repl, tools/run_renode.sh | same images (UART) | TEST_RESULTS.md |
| ARM Linux | toolchain-arm-linux-gnueabihf.cmake | ctest under qemu-arm | ARM_COMPATIBILITY.md |
| Hardware model | — | — | HARDWARE_COMPATIBILITY.md |
| Memory and stack | tools/stack_worstcase.py | M55 high-water | MEMORY_USAGE.md, MEMORY_USAGE_STACK.md |
| Performance, v3 vs v4 | arm_target/m55/bench_v3v4.c, tools/bench_v3v4.sh | — | PERFORMANCE_RESULTS.md |
| Threads | — | test_v4_threads, TSan | MEMORY_USAGE_STACK.md |
| Everything in one command | tools/build_all.sh | all tiers | BUILD_INSTRUCTIONS.md |
| Raw logs | reports/v4/ | — | — |
| Status of every item | — | — | MASTER_REQUIREMENTS.md, REMAINING_TASKS.md |
