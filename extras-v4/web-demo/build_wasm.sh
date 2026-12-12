#!/usr/bin/env bash
# Build the real C engine to WebAssembly (clang wasm32, no emscripten) and inline
# it (base64) into a single self-contained index.html.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"

clang --target=wasm32 -nostdlib -O2 -ffreestanding -I"$ROOT/include" -I"$ROOT/arabic" \
  -Wl,--no-entry \
  -Wl,--export=gae_run -Wl,--export=gae_run_cps -Wl,--export=gae_in_ptr \
  -Wl,--export=gae_out_ptr -Wl,--export=gae_cps_ptr -Wl,--export=gae_in_cap \
  -Wl,--export=gae_version_str \
  "$ROOT"/src/gae_utf8.c "$ROOT"/src/gae_tables.c "$ROOT"/src/gae_shape.c \
  "$ROOT"/src/gae_bidi.c "$ROOT"/src/gae_text.c "$ROOT"/src/gae_font.c \
  "$ROOT"/src/gae_digits.c "$ROOT"/src/gae_justify.c "$HERE"/gae_wasm.c \
  -o "$HERE/gae.wasm"

B64="$(base64 -w0 "$HERE/gae.wasm")"
python3 - "$HERE/index.template.html" "$HERE/index.html" "$B64" <<'PY'
import sys
tpl, out, b64 = sys.argv[1], sys.argv[2], sys.argv[3]
html = open(tpl, encoding='utf-8').read().replace('__WASM_B64__', b64)
open(out, 'w', encoding='utf-8').write(html)
print("wrote", out, "(", len(html), "bytes )")
PY
echo "gae.wasm $(wc -c < "$HERE/gae.wasm") bytes"
