# KNOWN_LIMITATIONS (honest)

## Text engine
- **BiDi is a pragmatic subset of UAX#9.** Implemented: strong types, numbers
  (EN/AN, EN→AN after AL), W5-lite (ET joins adjacent numbers), neutral
  resolution, L2 reordering, L4 bracket mirroring. **Not** implemented: explicit
  embeddings/overrides (LRE/RLE/LRO/RLO/PDF), isolates (LRI/RLI/FSI/PDI), and
  full bracket-pair resolution (BD16). Correct for notifications, menus and
  mixed Arabic/English/number lines; adversarial nested-embedding text may differ.
- **Brackets:** mirrored by level (L4), not paired by BD16. Common cases
  (`(Hello)` inside Arabic, `(ناجح)`) are correct; deeply nested or unbalanced
  brackets may not match the full algorithm.
- **Glyphs:** the engine selects Unicode presentation forms; the device font must
  supply the glyphs (U+FE70–FEFF, lam-alef U+FEF5–FEFC). No bitmaps are bundled.
- **Shaping scope:** Arabic (+ the common letters in the generated table). Persian
  and Urdu letter variants are not yet in the table (easy to add via the tool).

## Memory
- Reentrancy puts wrapper scratch on the **stack** (≈ `GAE_MAX_CPS` × a few bytes).
  Lower `GAE_MAX_CPS` for small RTOS task stacks, or use the zero-scratch
  low-level API (`gae_shape_logical` + `gae_bidi_*`) with caller buffers.

## Hardware / emulator (see HARDWARE_AUDIT.md)
- **Not run on physical Even Realities G2 / Apollo5 silicon** — none available.
- **The G2-Hardware-Bench repo could not be fetched in this session** (GitHub
  access not enabled for it here), and **no emulator toolchain is present**
  (Renode, .NET/mono, Ghidra, rizin, qemu-system are absent). So the emulator
  study/completion and the 2.5.0.14 boot-test could not be performed here.
  These are classified honestly, not faked. See REMAINING_TASKS.md.
