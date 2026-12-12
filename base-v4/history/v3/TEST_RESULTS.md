# TEST_RESULTS

All results below were produced by building and running the code in this
package. Reproduce with `BUILD_INSTRUCTIONS.md`.

## Automated suite (tests/test_all.c) — 33 checks
| Group | Checks | Result |
|-------|-------:|--------|
| Shaping: isolated/initial/medial/final forms | 4 | PASS |
| Lam-alef ligatures (isolated FEF B, final FEFC) | 2 | PASS |
| Numbers stay LTR inside RTL (digit order preserved) | 1 | PASS |
| Mixed: leading Latin keeps paragraph LTR | 1 | PASS |
| Harakat transparent (no advance, keep joining) | 3 | PASS |
| Six required test sentences process OK | 6 | PASS |
| Language manager: all languages kept, no replace | 6 | PASS |
| Persistence round-trip restores active language | 3 | PASS |
| Font measurement + fallback chain | 4 | PASS |
| Word wrap | 1 | PASS |
| Resource manager (ar string, en fallback) | 2 | PASS |
| **Total** | **33** | **33 passed, 0 failed** |

- Desktop (x86-64, gcc 13): `33 passed, 0 failed`.
- **ARM (armv7, run under qemu-arm): `33 passed, 0 failed`.**

## Required test sentences — shaped visual output (simulator)
| Input (logical) | Visual (shaped + reordered) |
|---|---|
| مرحبا بكم في عالم الجدة | ﺓﺪﺠﻟﺍ ﻢﻟﺎﻋ ﻲﻓ ﻢﻜﺑ ﺎﺒﺣﺮﻣ |
| جامعة النهرين – كلية هندسة المعلومات | ﺕﺎﻣﻮﻠﻌﻤﻟﺍ ﺔﺳﺪﻨﻫ ﺔﻴﻠﻛ – ﻦﻳﺮﻬﻨﻟﺍ ﺔﻌﻣﺎﺟ |
| موعد المحاضرة الساعة 10:30 صباحا | ﺎﺣﺎﺒﺻ 10:30 ﺔﻋﺎﺴﻟﺍ ﺓﺮﺿﺎﺤﻤﻟﺍ ﺪﻋﻮﻣ |
| لديك 15 رسالة جديدة من WhatsApp | WhatsApp ﻦﻣ ﺓﺪﻳﺪﺟ ﺔﻟﺎﺳﺭ 15 ﻚﻳﺪﻟ |
| Bluetooth متصل بنسبة 85% | Bluetooth ﺔﺒﺴﻨﺑ ﻞﺼﺘﻣ 85% |
| Hello مصطفى كيف حالك اليوم؟ | Hello ؟ﻡﻮﻴﻟﺍ ﻚﻟﺎﺣ ﻒﻴﻛ ﻰﻔﻄﺼﻣ |

Note: digit runs (10:30, 15, 85) keep left-to-right order; Arabic runs are
right-to-left; Latin words keep their place. The glyph codepoints are Unicode
Presentation Forms-B — a device renders them with an Arabic font (see
LVGL_COMPATIBILITY.md).

## Stability
- 1,000,000 consecutive `gae_process_utf8` calls: **0 errors**, bounded memory
  (no heap path). The core references no malloc/free/calloc/realloc/sbrk.

## Indicative timing (not cycle-accurate)
58-code-point mixed Arabic/Latin/number line, `gae_process_utf8`, 100k iters:
- x86-64 @ -O2: **~3.5 µs/call**
- ARM under qemu (emulated, indicative only): **~22.6 µs/call**
On real Cortex-M silicon the figure differs; measure on target before relying on it.

## v2.0 additions (measured)
- New suite `tests/test_edge.c`: 20/20 (empty text, invalid UTF-8, buffer bounds,
  over-long rejection, the 4 new sentences, percent-after-digits, brackets around
  English not flipped, harakat attached, per-glyph font metrics, runtime language
  switch, 5000 repeated runs).
- New suite `tests/test_threads.c`: 8 threads × 20000 concurrent shapes =
  **0 mismatches** (reentrancy verified).
- Desktop: main 33/33, edge 20/20, threads OK. ARM(qemu): main 33/33, edge 20/20.
- Real GUI screenshots: screenshots/test_sentences_desktop.png (10 sentences) and
  screenshots/v2_fixes_desktop.png (percent, brackets ar+en, harakat, mixed).
