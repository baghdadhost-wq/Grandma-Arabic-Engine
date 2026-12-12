# GHIDRA_NOTES (v4 status)

Ghidra was not used in v4 either. The firmware 2.5.0.14 image could not be downloaded (HTTP 403 from this work's network), so there was nothing to load. The engine does not depend on it; see ../KNOWN_LIMITATIONS.md.

---
_The text below is the v3 note, kept unchanged; v3 documents it refers to are in ../history/v3/._

# GHIDRA_NOTES

Ghidra was **not available** in this environment, so no Ghidra project is
included. This file records what a Ghidra pass would add and how to do it, for a
future maintainer — without pretending it was run.

## What Ghidra would contribute
- Auto-analysis of the reference image's ARM Thumb-2 functions to confirm the
  text/draw entry points and font-lookup calls.
- Cross-references from string tables to draw calls, confirming the "strings →
  renderer" interface GAE targets.

## How to run it later
1. Import the image as `ARM Cortex little-endian (v8)`.
2. Set the load base recovered by the static analysis (see analysis/).
3. Run auto-analysis; inspect references into the font/draw routines.

## Why GAE does not need it
GAE is original code and interfaces at the string/label layer (documented in
LVGL_COMPATIBILITY.md). The compatibility claims are verified by *building and
running* GAE on ARM (TEST_RESULTS.md), which does not depend on decompiling the
reference firmware.
