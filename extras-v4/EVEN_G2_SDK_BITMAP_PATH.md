# Getting Arabic onto a real Even G2 — the legitimate path

Goal: the grandmother reads Arabic on the glasses she is wearing. This document
describes the **only sanctioned** way to do that, with no firmware change and no
protection bypass.

## The situation
- The Even Realities G2 has **no official Arabic** in its UI/firmware today.
- Its firmware is proprietary and protected. We do **not** modify, emulate,
  bypass, or flash it. (Doing so is out of scope and refused.)
- But the G2 ships an **official SDK** that lets an app push a raw bitmap to the
  lens. That is the door we use.

## The sanctioned mechanism
Even Realities' developer SDK (`@evenrealities/even_hub_sdk`,
docs at hub.evenrealities.com/docs) exposes an API to send an image straight to
the display, e.g. `updateImageRawData`:

- Lens area: **576 × 288**, 16-shade green.
- Image container: up to **200 × 100 px**, up to **4 per page**.
- You hand it a bitmap; the firmware just shows it. No OS text engine involved,
  so the lack of Arabic in the firmware does not matter.

## How this engine fits
The firmware can't shape Arabic — so **we** shape it, off-device, and send
pixels:

```
Arabic UTF-8
   │
   ▼  gae / lv_arabic           (this project)
shape + lam-alef + harakat + BiDi + digit mapping   → visual-order glyphs
   │
   ▼  render each glyph individually, left→right by advance   (no re-shaping)
1-bpp / 16-shade bitmap for the lens region
   │
   ▼  Even G2 SDK  updateImageRawData(...)            (official API)
pixels on the lens
```

The critical rule (proven in v3): the engine emits **pre-shaped presentation
forms in visual order**. The renderer must place each glyph by its advance and
must **not** run any string shaper again, or the text re-reverses. The glasses-ui
simulation and the WASM web demo both render exactly this way, so they are a
faithful preview of what the lens would show.

## What ships in this repo toward that path
- `lv_arabic` — the shaping/measuring/wrapping library, buildable for the G2's
  Cortex-M class MCU (bare-metal archive provided) **and** for a host app.
- `glasses-ui/` — an LVGL simulation at the real lens resolution/palette, which
  is the same pipeline you would feed into a lens bitmap.
- `web-demo/` — the same engine in the browser, drawing glyph-by-glyph, to show
  the output without any device.

## What is still needed to reach the physical glasses
This repo produces correct lens-ready Arabic. The remaining work is integration
on the app side, and it is **ordinary app development**, not firmware work:

1. A host/companion app that uses the official Even SDK session.
2. Rasterize the engine's visual-order glyphs into the lens bitmap (a small
   draw loop; `tools/render_lib.py` shows the glyph-by-glyph method).
3. Call `updateImageRawData` with the bitmap.

A community reference that Arabic-on-G2 via the SDK is feasible:
github.com/wasimlhr/taraweeh-companion-g2 (an Arabic app for the G2).

## Sources
- support.evenrealities.com — language support page (no official Arabic).
- hub.evenrealities.com/docs — SDK and `updateImageRawData` image container.
- Community notes on the SDK image path (zenn.dev) and the Arabic community app
  above.

Everything here stays on the right side of the line: we add a language by
sending pixels through a published API, and we never touch the device's firmware
or protection.
