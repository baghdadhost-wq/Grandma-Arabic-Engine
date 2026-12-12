# Real stack / runtime-memory report (review items #5–#8)

The earlier "0.9 KB RAM" figure was **static RAM (.bss)** only. Runtime peak also
includes the **call-path stack**. Measured with `gcc -fstack-usage` (per-frame bytes).

## Per-frame stack (compiler-reported)
| function | desktop x86-64 | ARM Cortex-M4 |
|---|---|---|
| gae_process_utf8 (stack API) | 4192 | 4128 |
| gae_shape_bidi (stack API) | 2656 | 2600 |
| gae_bidi_reorder (stack API) | 3632 | 3608 |
| gae_shape_logical | 144 | 72 |
| gae_bidi_levels | 96 | 48 |
| **gae_process_utf8_ctx (caller-owned)** | **112** | **40** |
| **gae_shape_bidi_ctx** | **128** | **56** |
| **gae_bidi_reorder_buf** | **112** | **80** |

## Peak call-path stack (nested worst case)
| path | desktop | ARM Cortex-M4 |
|---|---|---|
| stack API (process_utf8 -> shape_bidi -> reorder) | ~10.2 KB | ~10.3 KB |
| **caller-owned ctx API** | **~0.4 KB** | **~0.18 KB** |

The caller-owned `gae_ctx_t` (sizeof = 10240 B at GAE_MAX_CPS=512) holds ALL scratch
and lives wherever the caller puts it (static, pool, or one per RTOS task). This keeps
multitasking (one ctx per task => no shared mutable state, verified race-free:
tests/test_ctx.c, 4 threads x 20000 ops, 0 failures) while cutting the deepest stack
frame from ~10 KB to a few hundred bytes. Lower GAE_MAX_CPS to shrink both RAM and ctx.

## Verified across tiers (do NOT treat one as proof of another)
| tier | tool | main | edge | ctx |
|---|---|---|---|---|
| Desktop x86-64 | gcc 13 | 33/33 | 20/20 | 0 fail |
| ARM Linux (user) | arm-linux-gnueabihf + qemu-arm | 33/33 | 20/20 | 0 fail |
| Bare-metal ARM | arm-none-eabi (.bin 4274 B, .bss 964 B, 0 heap) | builds+links | - | - |
| LVGL 9.3 render | FreeType, BiDi/shaping OFF in LVGL | screenshots/lvgl_render_freetype.png | - | - |
| Renode HW sim | NOT RUN (Renode absent; needs G2 bench repo) | blocked | - | - |
| Actual device | NOT RUN (no hardware) | blocked | - | - |
