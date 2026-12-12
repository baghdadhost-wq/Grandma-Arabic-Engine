# BUILD_INSTRUCTIONS — v4.0.0

## Tools (all from official sources; versions used in this work)
| Tool | Version | Ubuntu 24.04 package / source |
|---|---|---|
| CMake, GCC, make | 3.28, 13.2 | `cmake build-essential` |
| ARM bare-metal toolchain | 13.2.1 (newlib-nano) | `gcc-arm-none-eabi libnewlib-arm-none-eabi` |
| ARM Linux toolchain | 13.2 | `gcc-arm-linux-gnueabihf` |
| QEMU | 8.2.2 | `qemu-system-arm qemu-user` |
| Unicode 15.1 data and test files | 15.1.0 | `unicode-data` (installs /usr/share/unicode) |
| LVGL (only for the LVGL demo) | 9.3.0 | github.com/lvgl/lvgl, tag v9.3.0 |
| Renode (optional tier) | 1.17.0 | github.com/renode/renode release `renode-1.17.0.linux-portable.tar.gz` |
| Python 3 + freetype-py (only to regenerate fonts) | 3.12 | `python3 python3-freetype` or pip `freetype-py` |
| Valgrind, cppcheck (optional checks) | | `valgrind cppcheck` |

## Everything in one command
```sh
UCD_DIR=/usr/share/unicode LVGL_DIR=/path/lvgl-9.3.0 RENODE=/path/renode \
  tools/build_all.sh . out
cat out/summary.txt        # one PASS/FAIL line per tier
ls out/dist                # libraries, headers, ELF/BIN, SHA256SUMS
```
`LVGL_DIR` and `RENODE` may be left out; those tiers are then skipped (and reported as not run).

## Single tiers
Desktop:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DGAE_UCD_DIR=/usr/share/unicode
cmake --build build && ctest --test-dir build
```
Options: `-DGAE_SANITIZE=ON` (ASan+UBSan), `-DGAE_WITH_FONTS=OFF` (no bundled fonts),
`-DGAE_LVGL_DIR=<lvgl src> -DGAE_LVGL_LIB=<liblvgl.a>` (LVGL demo: `build/gae_lvgl_demo OUTDIR` writes the PNGs).

ARM Linux (tests run through qemu-arm automatically):
```sh
cmake -S . -B build-arm -DCMAKE_TOOLCHAIN_FILE=toolchain-arm-linux-gnueabihf.cmake -DGAE_UCD_DIR=/usr/share/unicode
cmake --build build-arm && ctest --test-dir build-arm
```

Cortex-M55 bare metal:
```sh
LVGL_DIR=/path/lvgl-9.3.0 tools/build_m55.sh . build-m55     # LVGL_DIR optional
tools/run_m55.sh build-m55 /usr/share/unicode [build/lvgl_demo_report.txt]
RENODE=/path/renode tools/run_renode.sh . build-m55 [build/lvgl_demo_report.txt]
```
Outputs in `build-m55/`: `lib/libgrandma_arabic.a`, `grandma_arabic_demo.elf/.bin`, `grandma_arabic_lvgl_demo.elf/.bin`,
test images, `.map` files, `size.txt`, `*.memusage.txt`. Memory regions are capped to the G2 model in
`arm_target/m55/link_g2_m55.ld`; a build that does not fit fails at link time.

Raw images: the G2 model has two load regions far apart, so each program gets `NAME.bin` (ITCM, load at
0x00000000, vector table first), `NAME_mram.bin` (MRAM, load at 0x28000000) and `NAME.hex` (both, with addresses).
A single `objcopy -O binary` would be about 670 MB of zero fill. `tools/run_m55.sh` loads the two `.bin` files at
those addresses in QEMU and checks that the output is identical to the ELF run.

Library only, any Cortex-M:
```sh
cmake -S . -B b -DCMAKE_TOOLCHAIN_FILE=toolchain-cortex-m55.cmake -DCMAKE_BUILD_TYPE=MinSizeRel -DGAE_BUILD_TESTS=OFF
cmake --build b      # b/libgrandma_arabic.a
```

## Measurements
```sh
tools/bench_v3v4.sh . <v3 source tree> build-m55 out-bench     # v3 vs v4 on M55
# static stack: compile src/*.c with -fstack-usage -fcallgraph-info=su, then
python3 tools/stack_worstcase.py <dir with .ci files> gae_text_box gae_engine_visual_utf8 ...
```

## Regenerating data (normally not needed; generated files are committed)
- Unicode tables: `python3 tools/gen_ucd_tables.py /usr/share/unicode src/gae_ucd_data.h`
- Fonts: `NOTO_DIR=/usr/share/fonts/truetype/noto tools/gen_all_fonts.sh` (Ubuntu `fonts-noto-core`, OFL)
- Golden data for the M55 self-test: build `tests/v4/gen_golden.c` on the desktop and run it
  (`> tests/v4/golden_data.h`).
