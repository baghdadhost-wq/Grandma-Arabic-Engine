# Memory budget (summary)

See MEMORY_USAGE.md for the measured table. Planning rule of thumb (Cortex-M4,
-Os):

- Flash: **~3.5 KB** for the full engine; ~2.1 KB if only the shaping+bidi path
  is linked with `--gc-sections`.
- RAM: convenience API ≈ `GAE_MAX_CPS * 13 B` of `.bss` (512 → ~7.5 KB,
  128 → ~1.9 KB). Low-level caller-buffer API ≈ **0 .bss**.
- Heap: **0**.
- Stack: dominated by `gae_bidi_reorder` index array
  (`GAE_MAX_CPS * sizeof(size_t)`), e.g. 2 KB at 512 on a 32-bit core.

Choose `GAE_MAX_CPS` = longest UI string you render in one call. Labels and
notifications are usually < 64 cps.
