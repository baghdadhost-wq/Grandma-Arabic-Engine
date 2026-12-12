# Architecture

```
UTF-8 in ──▶ gae_utf8_decode ──▶ [logical UTF-32]
                                      │
                                      ▼
                         gae_shape_logical   (src/gae_shape.c)
                          · joining types (D/R/C/U) from gae_arabic_tables.h
                          · skip transparent (harakat) when checking adjacency
                          · pick isolated/initial/medial/final form
                          · lam-alef ligature detection
                                      │
                                      ▼  [shaped UTF-32, still logical order]
                         gae_bidi_levels     (src/gae_bidi.c)
                          · classify L/R/AL/EN/AN/neutral (subset of UAX#9)
                          · base dir (auto = first strong)
                          · EN after AL → AN; numbers get even level (LTR)
                          · neutrals resolve to surrounding / base
                                      │
                                      ▼  [per-cp levels]
                         gae_bidi_reorder    (UAX#9 rule L2)
                          · reverse runs from highest level down to 1
                                      │
                                      ▼  [visual UTF-32]
                         gae_utf32_encode ──▶ UTF-8 out (visual order)
```

## Modules
- **utf8** — UTF-8 ↔ UTF-32, strict validation.
- **tables** — lookups over the generated Unicode data; `gae_shape_form`.
- **shape** — contextual shaping + lam-alef.
- **bidi** — classification, level assignment, L2 reordering (documented subset).
- **text** — public `gae_shape_bidi`/`gae_process_utf8`/`gae_wrap`/`gae_version`.
- **lang** — language registry (keeps all), active selection, flash-blob persist.
- **font** — coverage, per-glyph advance, fallback chain, width measurement.
- **resource** — static string table keyed by (id, lang) with default fallback.
- **lvgl** — optional LVGL 9.3 adapter.

## Design rules
1. **No heap** anywhere in the core.
2. Convenience wrappers own bounded static scratch (`GAE_MAX_CPS`); the
   low-level API uses caller buffers only.
3. Clean-room data: tables are generated from the Unicode Standard by
   `tools/gen_arabic_tables.py`.
4. GAE decides *which glyph*; the font supplies the *picture*.

## BiDi scope (honest limitation)
`gae_bidi.c` implements a **pragmatic subset of UAX#9** sufficient for UI
strings: strong types, numbers (EN/AN with EN→AN after AL), neutral resolution,
and the L2 reordering rule. It does **not** implement explicit embedding/override
codes (LRE/RLE/PDF), isolates (LRI/RLI/FSI/PDI), or full bracket pairing (BD16).
For notifications, menu items and mixed Arabic/English/number lines this matches
the Unicode result; for adversarial nested-embedding text it may differ. This is
documented rather than hidden.
