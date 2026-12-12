# HARDWARE_AUDIT — Even Realities G2 S200 emulator (honest status)

**This audit could not be completed in this session.** The G2-Hardware-Bench repo
is not reachable here and no emulator toolchain is installed (see
REMAINING_TASKS.md). Per the golden rule ("do not invent specs, do not fake
results"), every component below is classified by what is *actually* known from
read-only static analysis of the reference firmware, and otherwise as **UNKNOWN —
needs repo + emulator + device**. Nothing here is a verified emulation result.

## What IS known (read-only static analysis of wow.evenota 2.5.0.14)
- Container: EVENOTA, 6 sections (codec, ble_em9305, touch, box, bootloader,
  firmware_ota). SHA-256 of the image verified = f6a55cd1…b652e.
- CPU class: ARM Cortex-M (Ambiq Apollo5 / AP510), Thumb-2.
- Bootloader vector table and app vector table recovered (SP/reset values).
- BLE: EM9305. These are observations, not an emulated run.

## 25-component status
| # | Component | Status | Basis |
|---|-----------|--------|-------|
| 1 | CPU Architecture | Partially known (Cortex-M/Apollo5) | static analysis |
| 2 | Memory Map | Partially known (VT bases) | static analysis |
| 3 | RAM | UNKNOWN — needs repo/device | — |
| 4 | MRAM | UNKNOWN — needs repo/device | — |
| 5 | Flash Storage | Partially known (image layout) | static analysis |
| 6 | External Memory | UNKNOWN | — |
| 7 | Interrupt Controller | UNKNOWN (NVIC implied by VT) | — |
| 8 | System Timers | UNKNOWN | — |
| 9 | Clock Configuration | UNKNOWN | — |
| 10 | DMA | UNKNOWN | — |
| 11 | GPU / Graphics Accel | UNKNOWN (custom Ambiq renderer referenced) | — |
| 12 | Display Controller | UNKNOWN | — |
| 13 | Framebuffer | UNKNOWN | — |
| 14 | Bluetooth | Partially known (EM9305) | static analysis |
| 15 | Inter-Device Comm | UNKNOWN | — |
| 16 | Touch Controller | Partially known (touch section present) | static analysis |
| 17 | Sensors | UNKNOWN | — |
| 18 | Power Management | UNKNOWN — not modeled in this revision | — |
| 19 | Battery Management | UNKNOWN — not modeled in this revision | — |
| 20 | Boot Sequence | Partially known (bootloader+app VTs) | static analysis |
| 21 | Reset Behavior | UNKNOWN | — |
| 22 | Peripheral Registers | UNKNOWN | — |
| 23 | Hardware Timing | UNKNOWN — needs device | — |
| 24 | Memory Allocation | UNKNOWN | — |
| 25 | Dual-Side Sync | UNKNOWN | — |

No component is claimed "complete and tested" because no emulation was run here.
The golden constraints (do not inflate RAM/flash/clock/display, do not disable
bounds checks, do not return fake success) are recorded and will govern any work
once the repo and emulator are available.
