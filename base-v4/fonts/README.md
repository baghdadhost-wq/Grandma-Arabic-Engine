# fonts/
GAE selects Unicode presentation forms; glyph bitmaps come from the device font.
The desktop screenshots use the system GNU FreeFont (FreeSerif), licensed GPLv3
with the font exception. For production, bundle an OFL font (e.g. Amiri or Noto
Naskh Arabic) built with lv_font_conv over ranges 0x20-0x7E, 0x660-0x66C,
0xFE70-0xFEFF, and include its OFL license file here. Not bundled to avoid
shipping a font binary without the matching license file. See REMAINING_TASKS.md.
