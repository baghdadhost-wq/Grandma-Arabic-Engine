# INTEGRATION_REQUIREMENTS — putting GAE on a real device

This is a forward-looking integration guide. It describes what a device team
needs to add Arabic via GAE **in their own firmware build**. GAE is a library;
it does not touch any existing firmware image.

## 1. Add the library
- Add `src/*.c` + `lvgl/gae_lvgl.c` to the firmware build, or link the prebuilt
  `libgrandma_arabic-armcm4.a`. Add `include/`, `arabic/`, `lvgl/` to includes.
- Set `-DGAE_MAX_CPS=<n>` to the longest UI string length (see MEMORY_USAGE.md).
- Toolchain: IAR, armclang or arm-none-eabi. Pure C99, no toolchain-specific code.

## 2. Keep every existing language
GAE **adds** a language; it never removes one. Register your existing languages
and Arabic side by side:
```c
gae_lang_register("en","English",GAE_DIR_LTR);
gae_lang_register("ar","Arabic", GAE_DIR_RTL);
/* ...all other shipped languages stay registered... */
```
The engine asserts (test group 7) that re-registering is idempotent and that no
language is replaced.

## 3. Fonts
Provide an Arabic-capable font covering U+FE70–FEFF and U+FEF5–FEFC (and your
Latin/digit ranges). Register a font fallback chain so mixed strings resolve
(`gae_font_chain_add(arabic); gae_font_chain_add(latin);`).

## 4. Rendering hook
- With LVGL 9.3: see LVGL_COMPATIBILITY.md (disable LV_USE_BIDI, call
  `gae_lvgl_prepare`).
- With a custom renderer: call `gae_shape_bidi` yourself and draw the returned
  visual-order code points through your glyph blitter.

## 5. Persistence without a filesystem
`gae_lang_save`/`gae_lang_load` serialize the active language into a 5-byte blob
you can store in any flash/EEPROM KV slot. No filesystem, no network required.

## 6. No OS / no network
The core needs neither. The desktop simulator is a host convenience only.

## 7. Memory budget sign-off
Before shipping, record on-target `.text`/`.bss` with your `GAE_MAX_CPS` and your
font size, and run `gae_tests` cross-compiled for your core (33/33 expected).

## Reference-device notes
The studied reference class (Apollo5/Cortex-M, LVGL 9.3, IAR, custom Ambiq
renderer) is compatible with the above with no special casing. GAE does not
require, read, or alter the reference firmware. See `reference/REFERENCE_NOTES.md`.

## Explicitly out of scope (by design and policy)
GAE never modifies, decrypts, re-signs or flashes third-party firmware. Shipping
Arabic on a specific product is the device owner's integration, done in their own
signed build with their own toolchain.
