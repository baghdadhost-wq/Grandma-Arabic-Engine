# KNOWN_LIMITATIONS — v4.0.0 (honest list)

## Not tested / not available
- **No real G2 device test.** Everything on Cortex-M55 ran in QEMU 8.2.2 (mps3-an547) and Renode 1.17.0, with memory
  limited to the G2 model. Real clock, caches, wait states, the firmware's memory use and its LVGL build are unknown.
- **Firmware 2.5.0.14 was not obtained** (download returned HTTP 403 to this work's network), so its SHA-256 was not
  re-checked and it was not studied with Ghidra/REA in v4. Statements about the firmware (LVGL 9.3, IAR, Ambiq draw path,
  `s200_font.bin`) come from the task description and the G2-Hardware-Bench notes only.
- **Timing is in executed instructions, not cycles.** Wall-clock figures in PERFORMANCE_RESULTS.md are estimates.
- Official Unicode test files were taken from Ubuntu's `unicode-data` 15.1 package because www.unicode.org returned 403.
  They are the official files, repackaged.
- The Unicode conformance runners need semihosting file access, so on Renode only the demo, unit tests and LVGL demo ran.
- LVGL PARTIAL render mode and `LV_USE_OS` with threaded draw units were not tested.

## Text behaviour that follows Unicode and may surprise
- UAX #9 rule W2 makes digits after Arabic letters "Arabic numbers": `85%` in an Arabic sentence is shown as `%85`,
  `07:30 AM` as `AM 07:30` (read right to left). This matches browsers. Wrap with LRI…PDI to force `85%`.
- `GAE_DIR_AUTO` follows UAX #9 (first strong letter). A notification that starts with an English word ("Bluetooth …")
  becomes LTR; `GAE_DIR_AUTO_MAJORITY` (HL1 tailoring: more Arabic than Latin letters → RTL) is offered for that case.
- LineBreakTest passes with the LB25 "example 7" tailoring the test file uses; plain LB25 differs for some number sequences.

## Shaping and fonts
- Shaping uses Unicode joining types and the Arabic Presentation Forms (U+FB50–FEFF); there is no OpenType GSUB/GPOS
  engine at run time (HarfBuzz is not linked into the library). Consequences: ligatures are lam-alef and the optional
  Allah ligature only; mark positions use the base's ink box (above/below, stacked), not font anchors.
- Glyph coverage: Arabic font 234 glyphs (letters U+0621–064A, tatweel, harakat U+064B–0655, Arabic-Indic digits U+0660–0669, Arabic
  punctuation, superscript alef, alef wasla, the Persian letters پ چ ژ ڤ ک گ ی, their presentation forms, lam-alef and
  Allah ligatures); Latin font 221 glyphs. **Persian digits U+06F0–06F9 are not in the font**, so `GAE_DIGITS_PERSIAN`
  output is drawn as boxes until the font is regenerated with them. Other letters (e.g. Urdu ٹ ڈ ے, Pashto, Syriac) are
  shaped correctly but drawn as missing-glyph boxes.
- Emoji have no colour glyphs; each emoji is drawn as a box (grapheme clusters are kept together).
- Fonts are pre-rasterised bitmaps at 16/20/24/32 px (text is still composed at run time; no sentence images). Other
  sizes need regeneration with `tools/gen_font.py`.
- Kashida (tatweel) justification is not implemented; justified alignment is not offered.

## API
- The kept v3 modules (`gae_lang`, `gae_font`, `gae_resource`) still use module globals (892 B) and are not task-safe,
  as in v3. The v4 equivalents (`gae_langreg_t`, `gae_fontset_t`, string tables) are caller-owned and task-safe.
- The v3 convenience calls (`gae_process_utf8`, `gae_shape_bidi`) use a 4.5 KB internal stack buffer (was 10 KB);
  paragraphs longer than 256 code points return `GAE_E_RANGE` there. Use the `_ctx` or v4 arena API for long text.
- Layout handles paragraphs up to the arena size in one piece; longer paragraphs are split into chunks (after the
  last space in the second half of the chunk, else at a grapheme start). Each chunk keeps the paragraph direction, but
  BiDi and line breaking are resolved per chunk, so a bracket pair or isolate split by a chunk boundary may resolve
  differently from one-piece processing (flag `GAE_LINE_CHUNKED`). With a 1,024-code-point arena this only affects
  paragraphs longer than 1,024 code points.
- `GAE_LANG_MAX` = 8 languages and `GAE_NOTIF_MAX` = 8 notifications by default (compile-time).
