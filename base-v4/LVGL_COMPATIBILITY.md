# LVGL_COMPATIBILITY — LVGL 9.3.0

Tested against the official LVGL v9.3.0 source (read-only copy, not included in the package; fetch it from
github.com/lvgl/lvgl tag v9.3.0). Builds: desktop (x86-64) and Cortex-M55 (`tools/build_m55.sh` with `LVGL_DIR`).

## Two ways to show Arabic in LVGL
1. **`gae_lv_font_t` — an `lv_font_t` backed by GAE fonts** (`gae_lv_font_init`). Stock widgets can then draw Arabic glyphs (tested with `lv_label`), as long as the text it gets is already shaped and in visual order
   (`gae_lvgl_prepare` / `gae_lvgl_set_label` do that). Used in screen 05 (English UI, Arabic content in stock labels).
   `get_glyph_dsc` reports real advance, box and offsets; `get_glyph_bitmap` expands the 4-bit glyph to A8.
2. **`gae_lv_text` — a GAE text object** (`gae_lv_text_create/set/scroll_to`). It lays the text out itself (UAX #9 per
   line, UAX #14 wrapping, marks stacked, alignment) in `LV_EVENT_DRAW_MAIN` and draws each glyph with
   `lv_draw_letter`. Supports long text, scrolling, a highlighted line (teleprompter) and missing-glyph boxes.

## Settings that matter
| lv_conf.h | Value | Why |
|---|---|---|
| `LV_USE_BIDI` | 0 | GAE does BiDi; LVGL doing it again would reverse the text a second time |
| `LV_USE_ARABIC_PERSIAN_CHARS` | 0 | GAE does shaping |
| `LV_COLOR_DEPTH` | 8 (demo) | grey levels; the panel uses 4-bit ink |
| `LV_USE_OS` | 0 (demo) | draw tasks run at once, so the glyph pointer passed to `lv_draw_letter` stays valid |
| `LV_MEM_SIZE` | 48 KB (demo) | measured peak use 10,036 B on M55 |
Labels that receive prepared text are forced to `LV_BASE_DIR_LTR`.

## Details checked in LVGL 9.3 source
- `lv_draw_letter` positions the box at `point.x + ofs_x − adv/2`, `point.y − box_h − ofs_y`; the object converts its
  layout coordinates accordingly (lvgl/gae_lvgl.c).
- Render mode FULL was used in the demo. PARTIAL mode was not tested in this work.
- If `LV_USE_OS` is enabled and draw units run in other threads, the font and text must stay alive until the frame is
  flushed (they are static in the demo).

## Results
- 10 screens, 13 frames: home, settings in Arabic, language picker (Arabic added beside English/German/French), dynamic
  notifications, English UI with Arabic content, lecture, teleprompter (2 steps), date and time, long text (3 scroll
  positions with scrollbar), all 14 sentences at 16 px. PNGs in `screenshots/v4/`.
- The same program on emulated Cortex-M55 (QEMU and Renode) produces frames identical to the desktop PNGs (CRC-32).
- The firmware's own LVGL build (IAR, Ambiq draw unit `lv_draw_ambiq_letter.c`) was **not** available, so integration with
  it is untested. The adapter uses only public LVGL 9.3 API (`lv_font_t` callbacks, `lv_draw_letter`, `lv_draw_rect`).
