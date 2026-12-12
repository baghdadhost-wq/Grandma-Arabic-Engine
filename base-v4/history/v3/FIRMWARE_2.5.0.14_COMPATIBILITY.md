# FIRMWARE_2.5.0.14_COMPATIBILITY

## Verified here (read-only, static)
- Reference image `wow.evenota` SHA-256 **matches the stated hash exactly**:
  `f6a55cd1826634830cf054897c9e8dbfa56705054db7e71bafaef1af608b652e`
  (size 4,591,169 bytes).
- Container: EVENOTA, 6 sections — codec, ble_em9305, touch, box,
  s200_bootloader, s200_firmware_ota. Version string s200_v2.5.0.14.
- CPU class: ARM Cortex-M (Ambiq Apollo5 / AP510). Bootloader + app vector
  tables recovered in earlier analysis.

## NOT verified here (honest)
- **Boot test of 2.5.0.14 in an emulator was not performed** — no emulator and no
  repo in this session (see G2_HARDWARE_BENCH_COMPATIBILITY.md). Loading a file is
  not booting; a first frame is not full-system success; one side is not the whole
  device. None of these are claimed.
- Internal equivalence of 2.5.0.14 vs the older 2.4.0.24 is **not assumed**; it
  would be compared once the bench is available.

## Previous analysis
The team inspected the reference firmware without modifying it. No decryption, no signature bypass, no
bootloader/power-circuit changes, no flashing. The firmware binary is **not**
included in this package.
