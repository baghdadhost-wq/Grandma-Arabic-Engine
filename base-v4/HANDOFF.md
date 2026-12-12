# HANDOFF — Grandma Arabic Engine v4.0.0

## State
v4.0.0 is complete within what can be verified without a physical G2.
Everything listed in MASTER_REQUIREMENTS.md as ✅ was verified by a test run
recorded in reports/v4/ and in TEST_RESULTS.md.

## Rebuild and re-test everything
```
UCD_DIR=/usr/share/unicode \
LVGL_DIR=/path/to/lvgl-9.3.0 \
RENODE=/path/to/renode \
tools/build_all.sh . out
cat out/summary.txt
```
Each tier is optional: without UCD_DIR the conformance runs are skipped,
without LVGL_DIR the LVGL tiers are skipped, without RENODE the Renode tier is
skipped. Skipped tiers are reported as SKIP, never as PASS.

## Where to start reading
1. README.md — overview and API
2. MASTER_REQUIREMENTS.md — every requested item and its status
3. TEST_RESULTS.md — what ran, on which tier, with numbers
4. KNOWN_LIMITATIONS.md and REMAINING_TASKS.md — what is not done and why
5. INTEGRATION_REQUIREMENTS.md — how to put the engine into firmware

## Open items (details in REMAINING_TASKS.md)
- No test on a physical G2 (no device; flashing is outside this work).
- Firmware 2.5.0.14 was not downloaded (HTTP 403 from this work's network), so
  nothing in this package is checked against it.
- CPU time is measured as executed instructions; the G2 clock and cycle cost are
  not documented, so all milliseconds are estimates.
- Shaping covers lam-alef and the Allah ligature, without a full OpenType GSUB.
- Persian digits U+06F0–06F9 are not in the bundled Arabic font subset.

## Release history
Original repositories untouched; firmware not modified, repackaged or
included; no protection or signing bypassed; no flashing; emulated hardware no
larger or faster than the documented G2 (see HARDWARE_COMPATIBILITY.md).
