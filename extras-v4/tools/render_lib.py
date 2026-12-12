# Render helper for Grandma-Arabic-Engine OUTPUT (already visual-order + shaped).
# IMPORTANT: the engine emits pre-shaped presentation forms in visual order.
# Passing that whole string to PIL/HarfBuzz (even direction="ltr") makes HarfBuzz
# RE-SHAPE it and mis-connect the glyphs (looks reversed). The real embedded target
# (e.g. LVGL) places each glyph bitmap by its advance with NO reshaping. We do the
# same here: draw glyph-by-glyph, left to right, by advance. This faithfully shows
# the engine output.
import subprocess
from PIL import Image, ImageDraw, ImageFont, features
HAS_RAQM = features.check('raqm')
FONT="/usr/share/fonts/truetype/freefont/FreeSerif.ttf"
def vis(s): return subprocess.run(["/tmp/gae_vis",s],capture_output=True).stdout.decode("utf-8")
def _advance(d,ch,font):
    try: return d.textlength(ch,font=font,direction="ltr")
    except Exception: return d.textlength(ch,font=font)
def width(d,text,font):
    return sum(_advance(d,ch,font) for ch in text)
# keep old name used by scripts
def length(d,text,font): return width(d,text,font)
def draw_line(d, xy, text, font, fill, right_x=None):
    """Draw engine visual-order output glyph-by-glyph (no reshaping/reordering)."""
    x,y=xy
    if right_x is not None:
        x=right_x-width(d,text,font)
    for ch in text:
        d.text((x,y),ch,font=font,fill=fill)
        x+=_advance(d,ch,font)
