# MASTER_REQUIREMENTS — status of every requested item (v4.0.0)

Legend: ✅ done and verified by a test run · 🟡 done with documented limits · ⛔ blocked (reason given) · ❌ not done

## Sources and rules
| Item | Status | Evidence |
|---|---|---|
| G2-2 v3 source snapshot used for development | ✅ | cloned @ 6c17d4c; no push; PROGRESS.md |
| Package SHA-256 6cc49cc0…0f41 | 🟡 | recorded hash belongs to the original zip; the GitHub tree was used and its commit recorded (PROGRESS.md) |
| Reference G2-Hardware-Bench read-only, verify its claims | ✅ | @ 57f350c; facts used are labelled "documented, not measured" (HARDWARE_COMPATIBILITY.md) |
| Firmware 2.5.0.14 as read-only reference, SHA-256 check | ⛔ | download refused (HTTP 403) by this work's network; not included in any output |
| Firmware operations in this release | Recorded | The team did not change or flash firmware or bypass signing or protection |
| Install tools only from official sources | ✅ | Ubuntu archive, github.com/lvgl, github.com/renode (BUILD_INSTRUCTIONS.md) |
| Emulation no stronger than the device (memory, clock, architecture, screen) | ✅ | link script and Renode board limited to G2 sizes; Cortex-M55; 576×288; timings as instructions |
| No invented results; unrun tests not counted | ✅ | TEST_RESULTS.md lists not-run items |

## Section 8 — text engine
| Item | Status | Evidence |
|---|---|---|
| UAX #9 BiDi | ✅ | BidiTest 770,241/0, BidiCharacterTest 91,707/0 (desktop and M55) |
| UAX #14 line breaking | ✅ | LineBreakTest 10,274/0 (LB25 tailoring as in the test file) |
| UAX #29 graphemes/words | ✅ | GraphemeBreakTest 1,187/0, WordBreakTest 1,826/0 |
| Contextual shaping, lam-alef, ligatures | 🟡 | lam-alef + Allah only; no GSUB (KNOWN_LIMITATIONS.md) |
| Combining marks, harakat, tanween, shadda | ✅ | test_v4_core, test_v4_layout (marks over/under base, no collisions) |
| ZWJ / ZWNJ | ✅ | test_v4_core |
| Mixed Arabic/English, RTL/LTR, mirrored punctuation | ✅ | 14 sentences, brackets «[()]», isolates |
| Arabic and Western digits | ✅ | digit modes tested; Persian digits not in font (🟡) |
| Dynamic wrapping, alignment | ✅ | test_v4_layout |
| Font fallback | ✅ | font sets (Arabic → Latin → box) |
| Language persistence | ✅ | CRC blob save/load tests |
| Dynamic notifications | ✅ | notification queue tests; LVGL screen 04 |
| Arabic added as extra language, works while UI is English | ✅ | registry tests; LVGL screens 03 and 05 |
| Document complete/partial/unsupported | ✅ | KNOWN_LIMITATIONS.md |

## Section 9 — fonts and UI
| Item | Status | Evidence |
|---|---|---|
| Open-licensed Arabic font with licence | ✅ | Noto Sans Arabic, OFL 1.1 (fonts/OFL.txt) |
| Real glyph widths, correct marks, no clipping/overlap | ✅ | test_v4_layout pixel checks |
| Several sizes, clear at small size, optimised storage | ✅ | 16/20/24/32 px, 4-bit; sizes in MEMORY_USAGE.md |
| Runtime language switch | ✅ | registry + LVGL demo |
| LVGL 9.3 UI: home, settings, language picker, notifications, long text, lecture, teleprompter, date/time | ✅ | screenshots/v4/*.png (13 frames) |
| Real screenshots | ✅ | rendered by LVGL 9.3; identical on emulated M55 |

## Section 10–12 — targets and measurements
| Item | Status | Evidence |
|---|---|---|
| Desktop build and tests | ✅ | 12/12 |
| ARM Linux build and tests | ✅ | 12/12 under qemu-arm |
| Bare-metal ARM (Cortex-M55) | ✅ | QEMU mps3-an547: all pass |
| LVGL integration build | ✅ | desktop and M55 |
| Standalone embedded test app | ✅ | grandma_arabic_demo.elf/.bin, grandma_arabic_lvgl_demo.elf/.bin |
| Outputs libgrandma_arabic.a, grandma_arabic.h, demo .elf/.bin | ✅ | dist/ in the package |
| Renode | ✅ | Renode 1.17.0, demo + unit tests + LVGL demo |
| Physical device | ⛔ | no device; flashing not allowed |
| Flash, RAM, stack, heap, context, fonts, framebuffer, leaks | ✅ | MEMORY_USAGE.md, MEMORY_USAGE_STACK.md, Valgrind |
| CPU cycles / real time | 🟡 | instructions measured; cycles and clock unknown; time estimated and labelled |
| v3 vs v4 comparison | ✅ | PERFORMANCE_RESULTS.md, bench_v3v4 |
| Total runtime memory incl. nested call paths | ✅ | static call-graph worst case + measured high-water |
| Multitasking without shared buffers | ✅ | v4 API has no mutable globals; threads + TSan clean |

## Section 13 — test texts
| Item | Status |
|---|---|
| 14 required sentences | ✅ (core, layout, M55 golden, LVGL screen 10) |
| Long texts, harakat, tanween, nested brackets, emoji | ✅ |
| Invalid input | ✅ (invalid UTF-8, NULL arguments, bad dates, corrupt blobs) |
| Out of memory | ✅ (tiny arena, over capacity, small output buffer, full registry/queue; canary shows no stray writes) |

## Section 14–15 — documents and package
| Item | Status |
|---|---|
| 17 documents | ✅ (this folder) |
| Sources, scripts, libraries, tests, images, reports | ✅ |
| Zip, extract to new folder, rebuild, re-test, SHA-256 | ✅ see TEST_RESULTS.md "Clean-package verification" |
