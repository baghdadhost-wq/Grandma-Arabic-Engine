# MASTER_REQUIREMENTS — status of every requested item

Legend: ✅ done & verified · 🟡 done, limits documented · ⛔ blocked (needs repo/emulator/device)

## Arabic engine (independent software)
- ✅ Independent clean-room project, no vendored firmware/LVGL
- ✅ UTF-8, Unicode, shaping (iso/ini/med/fin), lam-alef, diacritics
- ✅ Glyph selection (presentation forms), RTL, BiDi (subset), mixed language
- ✅ Arabic + Western numbers; % stays with number (v2 fix)
- ✅ Bracket handling around English not flipped (v2 L4 fix)
- ✅ Harakat stay attached on reorder (v2 cluster fix)
- ✅ Word wrap, text alignment via measure, font fallback
- ✅ Language registration (all kept), persistence (no filesystem)
- ✅ Dynamic text (not image-of-sentence); works while UI language is English
- ✅ No-malloc core; reentrant/thread-safe wrappers (v2)
- ✅ Requested API names: arabic_init/detect/shape/bidi/measure/wrap/render/deinit
- 🟡 Full UAX#9 (embeddings/isolates/BD16) — subset only, documented

## Builds & artifacts
- ✅ Desktop simulation build · ✅ ARM embedded build · ✅ static library
- ✅ LVGL 9.3 integration layer (adapter; LVGL not vendored)
- ✅ libgrandma_arabic.a, grandma_arabic.h, .elf, .bin
- ✅ Runs with no internet / no account / no OS dep / no filesystem / static mem

## Tests & evidence
- ✅ Automated tests (desktop + ARM/qemu): 33 + 20 + threads
- ✅ Real GUI screenshots (not terminal): screenshots/*.png, labelled desktop
- 🟡 Screenshots are desktop renders; emulator/device frames ⛔ (no emulator/device)

## Hardware bench / emulator / firmware 2.5.0.14
- ✅ Firmware SHA-256 verified = stated hash; static structure known
- ⛔ Clone/study/complete G2-Hardware-Bench — repo unreachable this session
- ⛔ Emulator audit of 25 components — no emulator/repo (honest UNKNOWN table)
- ⛔ Boot-test 2.5.0.14 in emulator — no emulator/device
- ⛔ On-silicon performance — no device

## Previous release
- ✅ Firmware read-only, not redistributed; no signature bypass; no bootloader/
  power changes; no flashing.

## Documentation
- ✅ README, PROGRESS, HANDOFF, TASK_INDEX, CHANGES_v2, MASTER_REQUIREMENTS,
  HARDWARE_AUDIT, FIRMWARE_2.5.0.14_COMPATIBILITY, G2_HARDWARE_BENCH_COMPATIBILITY,
  ARM/LVGL/MEMORY/PERFORMANCE/INTEGRATION/BUILD/TEST, KNOWN_LIMITATIONS,
  REMAINING_TASKS, architecture, memory-budget.
