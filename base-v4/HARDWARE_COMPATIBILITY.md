# HARDWARE_COMPATIBILITY — Even Realities G2 (S200), firmware 2.5.0.14

## Sources and how much they can be trusted
| Fact | Value used | Source | Status |
|---|---|---|---|
| CPU core | Arm Cortex-M55 (Armv8.1-M, FPU, Helium) | G2-Hardware-Bench (Renode model `cpuType: "cortex-m55"`), task description (Ambiq Apollo5 / AP510) | documented by the bench, not measured on a device |
| SoC | Ambiq Apollo510-family | task description, bench notes | not verified on a device |
| ITCM / DTCM / SRAM / MRAM | 256 KB / 512 KB / 3 MB / 3.75 MB | bench board model and notes | not measured on a device |
| CPU clock | **unknown** | Apollo510 public datasheet maximum ≈ 250 MHz; G2 setting undocumented | unknown |
| Display canvas | 576 × 288 | bench README (Even Hub app area) | documented, not measured |
| Ink depth | 4-bit packed | bench RUNTIME.md ("packed 4-bit ink") | documented, not measured |
| UI library | LVGL 9.3, custom Ambiq draw path (`lv_draw_ambiq_letter.c`), IAR build | task description | not verified (firmware not obtained) |
| Firmware 2.5.0.14 | SHA-256 f6a55cd1…b652e, 4,591,169 B | task description | **not downloaded**: cdn.evenreal.co returned HTTP 403 to this work's network; not studied in v4 |

## What GAE v4 does to fit that hardware
- Pure C99, no heap, no OS calls, no floating point in the engine; builds with `-mcpu=cortex-m55 -mthumb -mfloat-abi=hard`.
- Caller-owned memory only; the deepest v4 call path uses ≤ 516 B of stack.
- Renders straight into a 4-bit (L4) surface of 576×288 (82,944 B), or L8 / L1.
- Fonts are 4-bit coverage bitmaps (the same depth as the panel ink).
- Code + Unicode tables ≈ 62 KB; one font pair 32–98 KB depending on size.

## How it was tested (and how not)
| Test | Done | Honest limit |
|---|---|---|
| Cortex-M55 instruction set, FPU, MSPLIM stack limit | QEMU mps3-an547 and Renode 1.17.0 | emulators, not silicon |
| Memory no larger than the device | link script and Renode board map only the four G2 regions at their sizes; the build fails if anything does not fit | the real memory map and what the firmware already uses are unknown |
| Same results as desktop | 21 texts byte-identical (visual string + 24 px render); 13 LVGL frames identical | — |
| Timing | executed instructions counted | not cycles; caches, wait states and clock unknown |
| Real G2 | **not done** | no device available; flashing is forbidden by the task rules |
| Integration with the vendor firmware | **not done** | firmware not obtained; no patching, repackaging or signing bypass would be done in any case |

## What was not changed in emulation
Memory sizes, clock, architecture, screen size and drawing area are those of the model above. No test was made to pass by
giving the emulator more than the device has: the M55 stack is 16 KB with MSPLIM on, the newlib heap is 16 KB (1,264 B
used), and memory errors would fault (none occurred).
