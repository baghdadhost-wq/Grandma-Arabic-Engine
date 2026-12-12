# MEMORY_USAGE

Figures from `arm-none-eabi-size` on the Cortex-M4 (-Os) build in this package.

## Core static library (full engine), per translation unit
| Object | .text | .data | .bss |
|--------|------:|------:|-----:|
| gae_utf8   | 370 | 0 | 0 |
| gae_tables | 748 | 0 | 0 |
| gae_shape  | 466 | 0 | 0 |
| gae_bidi   | 632 | 0 | 0 |
| gae_text   | 368 | 0 | 6656 |
| gae_lang   | 474 | 4 | 356 |
| gae_font   | 266 | 0 | 20 |
| gae_resource | 144 | 0 | 516 |
| gae_lvgl   | 20 | 0 | 0 |
| **TOTAL**  | **3488** | **4** | **7548** |

- **Code: ~3.5 KB flash.** Fits comfortably in any Cortex-M part.
- **RAM (.bss): 7548 B at the default `GAE_MAX_CPS=512`.** This is almost
  entirely the *convenience-API scratch buffers* in `gae_text.c`
  (`gae_shape_bidi`/`gae_process_utf8` keep static logical/shaped/visual/level
  buffers so the caller needs none).

## Controlling RAM
`.bss` scales with `GAE_MAX_CPS` (code points handled per convenience call):
scratch ≈ `GAE_MAX_CPS * ~13 bytes`. Examples:
| GAE_MAX_CPS | approx .bss |
|---|---|
| 512 (default) | ~7.5 KB |
| 256 | ~3.8 KB |
| 128 | ~1.9 KB |
| 64  | ~1.0 KB |

Pick the smallest that fits your longest UI string (a notification/menu label
is typically < 64 cps).

## Zero-RAM option (no scratch at all)
Call the **low-level API** with your own buffers and skip the convenience
wrappers entirely:
- `gae_shape_logical(in, n, out, cap, &outn)` — caller buffers
- `gae_bidi_levels(...)` / `gae_bidi_reorder(...)` — caller buffers
These add **no .bss**; all working storage is the caller's. The only internal
stack use is `gae_bidi_reorder`'s index array (`GAE_MAX_CPS * sizeof(size_t)`),
which can also be lowered via `GAE_MAX_CPS` or replaced by a caller-provided
reorder if needed.

## Heap
**None.** Verified with `arm-none-eabi-nm` on the core archive: no references to
malloc/free/calloc/realloc/sbrk. GAE never allocates.

## Bare-metal demo image (shaping+bidi path only, --gc-sections)
`gae_firmware_demo.elf`: .text 2096 B, .bss 2632 B. Vector table verified:
initial SP = 0x20020000, reset handler = 0x08000013 (Thumb bit set).

## v2.0 update (measured)
- `.text` ~4.1 KB (W5/L4/cluster-reorder/compat API added).
- `.bss` ~0.9 KB — wrappers are now **reentrant** (scratch moved to stack), so the
  big v1 bss is gone. Remaining bss = language registry + string table.
- Stack rose (reentrancy); reorder uses uint16 cluster arrays to keep it small.
  Still tunable via `GAE_MAX_CPS`; low-level API remains zero-scratch.
