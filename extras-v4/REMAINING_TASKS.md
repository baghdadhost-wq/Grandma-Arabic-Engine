# Remaining tasks (honest, v3.0)

## Done in v3.0
- Render double-BiDi fixed; correct desktop + LVGL screenshots attached.
- Real stack measured (desktop + ARM); caller-owned ctx API added & tested; real-font
  glyph-width test added. All 5 desktop suites + ARM(qemu) pass.
- Real LVGL 9.3 + FreeType render produced (reproducible build script).

## Blocked — needs input from you (cannot be faked)
1. G2-Hardware-Bench repo: not reachable from this session (403). Upload a zip of the
   repo WITH submodules to the project, and I will: study it, audit the 25 HW components
   against sources, and complete the Renode "Blackwall" emulator locally (never editing
   your GitHub repo).
2. Renode boot of firmware 2.5.0.14: needs Renode + a working Apollo5 platform model
   (item 1) installed. Not demonstrable in this environment yet.
3. 25-component hardware-match audit with prev/new/reason/source/confidence: needs the
   datasheets / bench repo (item 1). HARDWARE_AUDIT.md currently lists each component as
   "unknown — needs source", deliberately not guessed.
4. On-silicon performance and actual-device boot: requires a physical test device.

## Previous test environment
- The previous review verified the reference firmware digest. The release contains no vendor firmware.
- The team did not change the bootloader or power controls, bypass signing, or flash a device.
- The previous session left the original GitHub repository unchanged.
