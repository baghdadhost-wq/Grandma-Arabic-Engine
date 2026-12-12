# TASK_INDEX — grandma's requirements → where each is satisfied

| # | Requirement | Where |
|---|-------------|-------|
| Independent project from scratch | whole repo; no vendored LVGL/firmware | README.md |
| Arabic as a NEW language, keep all others | src/gae_lang.c; test group 7 | INTEGRATION_REQUIREMENTS.md |
| Unicode shaping (iso/ini/med/fin) | src/gae_shape.c, arabic/ | TEST_RESULTS.md |
| Lam-alef ligatures | src/gae_shape.c, GAE_LAMALEF | TEST_RESULTS.md |
| Diacritics / harakat (transparent) | src/gae_tables.c (transparent ranges) | — |
| RTL + BiDi + mixed Arabic/English/numbers | src/gae_bidi.c | documentation/architecture.md |
| Arabic + Western digits | bidi EN/AN handling | TEST_RESULTS.md |
| Word wrapping / alignment | gae_wrap; gae_text_measure | — |
| Font management + fallback | src/gae_font.c | LVGL_COMPATIBILITY.md |
| String resources | src/gae_resource.c | — |
| Persistence (no filesystem) | gae_lang_save/load | INTEGRATION_REQUIREMENTS.md |
| No-malloc / static memory option | low-level API; GAE_MAX_CPS | MEMORY_USAGE.md |
| LVGL 9.3 compatibility layer | lvgl/gae_lvgl.* | LVGL_COMPATIBILITY.md |
| Static library libgrandma_arabic.a | CMake STATIC target | BUILD_INSTRUCTIONS.md |
| ARM test build in emulator + desktop | build-arm/gae_tests_arm (qemu), build/gae_tests | ARM_COMPATIBILITY.md |
| ELF + BIN | build-arm/gae_firmware_demo.elf/.bin | ARM_COMPATIBILITY.md |
| Desktop simulator (OS-independent core) | simulator/gae_sim.c | README.md |
| Automated tests | tests/test_all.c (33 checks) | TEST_RESULTS.md |
| REA used to study compatibility + differences | rea/REA_NOTES.md | LVGL/ARM compat |
| Memory/compat measurement report | MEMORY_USAGE.md | TEST_RESULTS.md |
| Future integration report | INTEGRATION_REQUIREMENTS.md | — |
| Keep reference firmware read-only, no flash/bypass | reference/REFERENCE_NOTES.md | — |
| Reports: ARM/LVGL/MEMORY/INTEGRATION/BUILD/TEST .md | repo root | — |
