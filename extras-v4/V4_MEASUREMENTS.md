# v4.0 — Performance & Memory Measurements

All figures measured in this build environment, not copied from memory.

## Code size (bare-metal Cortex-M4, soft-float, `-mcpu=cortex-m4 -mthumb`)
Measured with `arm-none-eabi-size` over the compiled objects in
`lv_arabic/out/arm-cortex-m/`:

| Section | Bytes | Notes |
|---|---|---|
| `.text` (code) | **6,646** | the whole engine + lv_arabic API |
| `.data` | 4 | |
| `.bss`  | 11,132 | see note |

The `.bss` is dominated by one optional **single-thread convenience context**
(~10 KB) inside `gae_lvgl.o`. Thread-safe callers pass their own `gae_ctx_t`
and avoid it entirely, so the mandatory static footprint is only a few hundred
bytes (language/resource tables). Real flash cost of the Arabic engine is
**≈ 6.6 KB**.

Per-object `.text` (Cortex-M): bidi 984, justify 1106, tables 834, text 758,
shape 466, utf8 370, font 266, digits 118, lv_arabic 828, lang 474, rest small.

## Working memory
- `gae_ctx_t` = **10,240 bytes** (`GAE_MAX_CPS` = 512 code points of scratch).
  One per concurrent task; may be static, pooled, or on the stack.
- For short labels the engine never touches the full buffer; cost scales with
  actual text length.
- No heap allocation anywhere in the engine.

## Throughput (x86-64, gcc -O2)
Full `gae_process_utf8_ctx` (digit-aware decode → shape → BiDi → UTF-8 encode)
on a 54-character mixed Arabic/English/digits string
("بسم الله الرحمن الرحيم، النتيجة 85% (ناجح) مع Dr. Ahmed", 88 UTF-8 bytes):

- **4.30 µs per call** → ≈ 230,000 full re-shapes/second on one core.

For an embedded UI this means a full-screen re-shape is far below one frame even
on a slow MCU; shaping is not the bottleneck.

## Library archive sizes (`liblv_arabic.a`, with symbols)
| Target | Archive |
|---|---|
| desktop (x86-64) | 52 KB |
| ARM Linux (armhf) | 36 KB |
| Cortex-M4 | 33 KB |

(Archives carry symbol/debug overhead; linked code is the `.text` above.)

## Correctness
- Desktop `ctest`: **6/6 PASS** (gae_tests, test_edge, test_threads, test_ctx,
  test_realfont, test_v4).
- `lv_arabic` suite: **PASS on desktop and under qemu-arm-static (ARM)**.
- WASM build verified in Node: visual-order output matches the native engine
  (e.g. "النتيجة" → U+FE94 FEA0 FEF4 FE98 FEE8 FEDF FE8D).
