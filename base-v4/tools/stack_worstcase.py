#!/usr/bin/env python3
"""Static worst-case stack depth from GCC -fcallgraph-info=su (.ci) files.

Usage: stack_worstcase.py CI_DIR ENTRY [ENTRY...]
Indirect calls are resolved with the INDIRECT table below (callbacks the
library itself installs). Callbacks supplied by the application add their own
frames on top and are reported as such. External functions without a .ci node
(libc: memset, memcpy...) are counted as 0 bytes and listed."""
import glob, os, re, sys
INDIRECT = {
    "gae_engine_emit_line": ["put_utf8", "put32"],
    "place_line": ["metrics_cb", "draw_cb"],
}
node_re = re.compile(r'node: \{ title: "([^"]+)" label: "([^"]*)"')
edge_re = re.compile(r'edge: \{ sourcename: "([^"]+)" targetname: "([^"]+)"')
def short(t): return t.rsplit(":", 1)[-1] if ":" in t else t
size, calls = {}, {}
for f in glob.glob(os.path.join(sys.argv[1], "*.ci")):
    for line in open(f):
        m = node_re.search(line)
        if m:
            b = re.search(r'\\n(\d+) bytes', m.group(2))
            if b: size[short(m.group(1))] = int(b.group(1))
        m = edge_re.search(line)
        if m:
            s, t = short(m.group(1)), short(m.group(2))
            if t == "__indirect_call":
                for x in INDIRECT.get(s, ["<app-callback>"]): calls.setdefault(s, set()).add(x)
            else:
                calls.setdefault(s, set()).add(t)
memo, ext = {}, set()
def worst(fn, stack=()):
    if fn in stack: raise SystemExit("recursion through " + " -> ".join(stack + (fn,)))
    if fn in memo: return memo[fn]
    if fn not in size: ext.add(fn); return (0, [fn + "(ext,0)"])
    best = (0, [])
    for c in sorted(calls.get(fn, ())):
        r = worst(c, stack + (fn,))
        if r[0] > best[0]: best = r
    memo[fn] = (size[fn] + best[0], ["%s(%d)" % (fn, size[fn])] + best[1])
    return memo[fn]
for e in sys.argv[2:]:
    d, path = worst(e)
    print("%-28s %5d B  %s" % (e, d, " > ".join(path)))
print("external (counted 0 B):", ", ".join(sorted(ext - {"<app-callback>"})))
