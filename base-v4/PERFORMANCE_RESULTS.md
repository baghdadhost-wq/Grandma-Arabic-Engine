# PERFORMANCE_RESULTS — v4.0.0

## What the numbers are
- **Cortex-M55 (QEMU mps3-an547)**: QEMU runs with `-icount shift=5`, which makes the SysTick timer advance with executed
  instructions. Values are **executed instructions**, calibrated against a 2-instruction loop (1.0240 SysTick ticks per
  instruction). They are **not cycles**: QEMU does not model the M55 pipeline, caches, TCM/MRAM wait states or the Helium
  unit. The G2's real clock is **unknown** (Apollo510 datasheet maximum is about 250 MHz; the G2 setting is not documented).
- **Desktop** numbers are x86-64 host timings and say nothing about the device.

## Text processing on M55 (14 required sentences, reports/v4/demo_run.txt)
| # | Sentence | shape + bidi | layout + render 24 px L4 |
|---|---|---|---|
| 1 | مرحبا بكم في عالم الجدة | 22,997 | 193,435 |
| 2 | جامعة النهرين – كلية هندسة المعلومات | 35,723 | 302,047 |
| 3 | الأستاذ مصطفى علي عبدالكريم | 26,593 | 234,919 |
| 4 | موعد المحاضرة الساعة 10:30 صباحا | 30,390 | 271,930 |
| 5 | لديك 15 رسالة جديدة من WhatsApp | 27,018 | 286,928 |
| 6 | Bluetooth متصل بنسبة 85% | 19,812 | 232,308 |
| 7 | Hello مصطفى كيف حالك اليوم؟ | 25,095 | 247,031 |
| 8 | التاريخ 2026/12/12 والوقت 07:30 AM | 28,008 | 325,112 |
| 9 | السلام عليكم ورحمة الله وبركاته | 30,535 | 255,583 |
| 10 | وزارة التعليم العالي والبحث العلمي | 33,597 | 283,424 |
| 11 | النتيجة (ناجح) اليوم | 20,376 | 173,749 |
| 12 | السعر 12.50 دولار | 15,240 | 140,058 |
| 13 | خصم 85% حتى نهاية الأسبوع | 24,234 | 228,020 |
| 14 | المادة (40) من القانون رقم (23) لسنة 2008 | 38,697 | 368,427 |
| | **Total** | **378,315** | **3,542,971** |

Other operations on M55:
| Operation | Instructions |
|---|---|
| clear one 576×288 L4 frame (82,944 B) | 25,991 |
| long text 4,094 B at 20 px: 44 lines laid out + first screen drawn | 9,774,847 |
| same text scrolled to the middle | 10,070,205 |
| language switch + save + load | 1,993 |
| notification push (sanitise + direction) | 9,170 |
| date + time formatting | 2,176 |

*Estimated* wall time, assuming one instruction per cycle at 250 MHz (both assumptions unverified, real time will be longer
with wait states): one sentence ≤ 0.16 ms shape+bidi and ≤ 1.5 ms layout+render; long text screen ≈ 40 ms; an LVGL frame 6–32 ms.

## LVGL 9.3 frames on M55 (reports/v4/lvgl_m55_run.txt), full 576×288 L8 redraw
| Screen | Instructions |
|---|---|
| 01 home | 2,542,541 |
| 02 settings (Arabic) | 1,883,378 |
| 03 language picker | 1,594,428 |
| 04 notifications | 2,703,223 |
| 05 English UI with Arabic content | 3,178,243 |
| 06 lecture | 4,155,523 |
| 07 teleprompter (2 steps) | 3,074,229 / 2,918,067 |
| 08 date and time | 2,391,176 |
| 09 long text (3 scroll positions) | 7,704,909 / 7,861,864 / 7,416,462 |
| 10 all sentences at 16 px | 4,618,566 |
These include LVGL's own work (background fill of the whole frame, object tree, clipping).

## v3 vs v4 on M55, same API, same sentences (reports/v4/run_bench_v3.txt, run_bench_v4.txt)
`gae_process_utf8()` on the 14 sentences, both libraries built with identical flags and memory caps:
| | v3.0.0 | v4.0.0 | change |
|---|---|---|---|
| instructions, 14 sentences | 449,062 | 332,075 | −26 % |
| stack above idle | 10,328 B | 4,732 B | −54 % |
v4 does more work (full UAX #9 with brackets and isolates, strict UTF-8) and is still faster. Where the saving comes from
was not profiled function by function.

## Optimisation done in v4 (measured)
- Surface clear by `memset` instead of per-pixel writes; fast path for 4-bit glyphs fully inside the clip; mark tests use
  the bidi class already computed. Desktop Callgrind 154.6 M → 94.4 M instructions; M55 layout+render of the 14 sentences
  6.15 M → 3.54 M instructions (−42 %). Output is byte-identical before and after (golden test).

## Desktop (x86-64, for reference only)
LVGL demo frames: 0.12–0.74 ms each (screenshots/v4/lvgl_demo_report.txt). Official conformance suites: BidiTest +
BidiCharacterTest (862 k cases) in 0.27 s.
