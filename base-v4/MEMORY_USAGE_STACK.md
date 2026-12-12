# MEMORY_USAGE_STACK — worst-case stack, v4.0.0 (Cortex-M55, -Os)

Two independent methods, both on the Cortex-M55 build:

1. **Static**: GCC `-fstack-usage -fcallgraph-info=su`, then `tools/stack_worstcase.py` adds frames along the deepest call
   path (no recursion exists in GAE; the script fails if it finds any). Indirect calls are resolved to the callbacks the
   library installs; a callback the application passes to `gae_layout_walk` adds its own frame on top. libc `memset/memcpy/
   strlen` count as 0 B (leaf functions without frames in newlib-nano).
2. **Measured**: stack painted with a pattern before each call on the emulated M55 (QEMU), high-water read afterwards,
   minus the idle baseline. MSPLIM is set, so any overflow of the 16 KB stack would fault (none did).

## v4 API — static worst case (reports/v4/stack_static_v4_m55.txt)
| Entry point | Worst B | Deepest path |
|---|---|---|
| gae_engine_init | 20 | |
| gae_shape | 84 | gae_shape > gae_ucd_form |
| gae_breaks | 100 | > gae_uax14_breaks > lb1 > run_lookup |
| gae_fmt_time / gae_fmt_date | 112 / 120 | > sb_num > sb_s |
| gae_bidi_paragraph | 140 | > gae_bidi_resolve > gae_ucd_bracket |
| gae_engine_visual_utf8 | 228 | > gae_bidi_paragraph > gae_bidi_resolve > gae_ucd_bracket |
| gae_layout_draw | 276 | > gae_layout_walk > place_line > draw_cb > gae_draw_glyph > put |
| gae_layout_next | 300 (upper bound) | > place_line > callback > gae_draw_glyph |
| gae_text_width | 388 (upper bound) | > gae_layout_next > … |
| gae_text_box | 420 | > gae_layout_next > place_line > draw_cb > gae_draw_glyph > put |
| gae_notifq_push | 516 | gae_notifq_push (448: 96 code points for direction detection) > gae_utf8_copy_sanitized > dec1 |

`gae_layout_next` and `gae_text_width` really only call the metrics callback; the table charges them the larger draw callback,
so those two rows are upper bounds.

## Measured on the emulated M55 (reports/v4/demo_run.txt)
| Operation | High-water above idle | Static bound |
|---|---|---|
| shape + bidi of each of 21 texts | 140 B | 140 B (gae_bidi_paragraph) |
| layout + render of each of 21 texts | 332 B | 420 B (gae_text_box) |
| long text 4 KB, layout + first screen | 400 B | 420 B |
| whole LVGL demo (13 frames, LVGL + GAE) | 4,616 B whole stack incl. main and printf | — |

## Kept v3 API (now on the v4 engine)
| Entry point | v3.0.0 static | v3.0.0 measured | v4.0.0 static | v4.0.0 measured |
|---|---|---|---|---|
| gae_process_utf8 | 10,392 | 10,328 | 4,820 | 4,732 |
| gae_shape_bidi | 6,264 | — | 4,796 | — |
| gae_process_utf8_ctx | 200 (+10,240 B ctx) | — | 276 (+8,128 B ctx) | — |
| arabic_wrap | 2,128 | — | 2,164 | — |
The large frames of the legacy convenience calls are an internal 4.5 KB arena kept for v3 source compatibility. New code
should use the v4 API (caller-owned arena), whose deepest path is 516 B.

## Multitasking
No v4 function writes to global or static mutable data. Each task owns its `gae_engine_t` + arena (and surface, queue,
registry). Verified: 8 threads × 2,000 runs, 0 mismatches; GCC ThreadSanitizer 0 warnings. The kept v3 modules
(language/font/resource globals) are not task-safe, as in v3; v4 equivalents are caller-owned.
