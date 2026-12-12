# Grandma Arabic Engine — v3.0.0 changes

Builds on v2.0 (which added W5-lite %, L4 bracket mirroring, cluster-aware harakat,
reentrancy, thread test). v3.0 answers the independent review of v2.0.

## Review items addressed
1. "Arabic reversed/unreadable" in attached images — ROOT CAUSE: the render scripts
   used Pillow, and Pillow here has libraqm, so `d.text()` re-applied bidi+shaping to
   already-ordered engine output (double processing). FIX: tools/render_lib.py forces
   `direction="ltr"` and disables shaping features so the drawer shows engine output
   verbatim. Re-rendered screenshots now read correctly (screenshots/*.png).
2. render_sheet.py / render_bugs.py reviewed and rewritten onto render_lib.py.
3. Actual LVGL rendering (not Pillow): NEW real LVGL 9.3 + FreeType offscreen render.
   LVGL's own BiDi and Arabic shaping are OFF, so LVGL draws exactly what the engine
   emits. See screenshots/lvgl_render_freetype.png and lvgl-render/ (reproducible
   build script; LVGL itself is fetched, not bundled).
4. harakat / joining / percent / brackets verified in the final images (desktop + LVGL).
5. "0.9 KB" was .bss only. Measured real call-path stack with -fstack-usage; added
   MEMORY_USAGE_STACK.md with per-frame and peak numbers (desktop + ARM Cortex-M4).
6. ARM stack measured (Cortex-M4): process_utf8 4128 B/frame, peak path ~10.3 KB.
7. Memory management improved WITHOUT losing multitasking: new caller-owned context
   API (gae_ctx_t) moves all scratch out of the call path. One ctx per task keeps
   thread-safety (verified race-free) while peak stack drops ~10 KB -> a few hundred B.
8. Caller-owned work buffer tested: tests/test_ctx.c (identical output to stack API;
   4 threads x 20000 ops, 0 failures).
9. Real Arabic font + glyph width tested: tests/test_realfont.c loads REAL FreeSerif
   advances (tests/real_font_metrics.h, extracted via Pillow) and verifies gae_text_measure
   sums real per-glyph widths (variable, not fixed). 0 failures.
10. Clear readable images attached after fix (desktop sheets + LVGL render).

## New public API (additive, old API unchanged)
- include/gae_ctx.h: gae_ctx_t, gae_shape_bidi_ctx(), gae_process_utf8_ctx()
- src/gae_bidi.c: gae_bidi_reorder_buf() (caller cluster scratch) + thin stack wrapper

## Test tiers (independent — one does NOT prove another)
See TEST_TIERS.md. Summary: Desktop PASS, ARM-Linux(qemu) PASS, Bare-metal ARM builds,
LVGL render PASS; Renode HW-sim and Actual Device remain BLOCKED (no Renode, no G2 bench
repo access from this session, no hardware).
