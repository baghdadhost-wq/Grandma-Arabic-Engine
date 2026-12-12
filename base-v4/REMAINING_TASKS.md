# REMAINING_TASKS — after v4.0.0

## Blocked (need something this work could not have)
| Task | Blocked by | What would unblock it |
|---|---|---|
| Test on a real G2 (S200) | no device; flashing is not allowed by the task rules | a device and the owner's explicit approval of a test method that does not flash or bypass signing |
| Study firmware 2.5.0.14 (Ghidra/REA) and confirm its LVGL/font interfaces | firmware download returned HTTP 403 here | the firmware file supplied locally (SHA-256 checked first), study kept read-only |
| Integration into the vendor firmware | vendor build, signing and update process | vendor cooperation; GAE stays a separate library |
| Real cycle counts and clock | emulators count instructions only | device measurement or a cycle-accurate model |

## Could be done next (not blocking)
1. Regenerate the Arabic font with Persian digits U+06F0–06F9 and more Arabic-script letters (Urdu, Kurdish Sorani,
   Pashto), and add the missing Kurdish/Urdu presentation forms to the glyph map.
2. Optional OpenType mark anchors (precomputed from GPOS at font-generation time) for exact mark placement.
3. Kashida justification.
4. Helium (MVE) path for 4-bit glyph blending; measure on a cycle-accurate model or the device.
5. LVGL PARTIAL render mode and threaded draw units (`LV_USE_OS`) tests.
6. Unicode conformance runners for Renode (serve the test files through a memory image instead of semihosting).
7. A G2-shaped Renode board using the reference bench's verified peripheral model (only if it can be used without the
   vendor firmware or its assets).

## Done in v4 (was open after v3)
Full UAX #9; UAX #14/#29; strict UTF-8; caller-owned arena; ELF/BIN for Cortex-M55; LVGL 9.3 adapter and real
screenshots; long text; Renode tier; total-memory and stack measurement; v3 bugs fixed (see CHANGELOG.md).
