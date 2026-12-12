Built outputs of Grandma Arabic Engine v4.0.0, produced by tools/build_all.sh.

desktop-x86_64/libgrandma_arabic.a       engine for Linux x86-64
arm-linux-gnueabihf/libgrandma_arabic.a  engine for ARM Linux (hard-float)
cortex-m55/libgrandma_arabic.a           engine for bare-metal Cortex-M55 (G2 class)
cortex-m55/grandma_arabic_demo.*         standalone self-test app
cortex-m55/grandma_arabic_lvgl_demo.*    LVGL 9.3 UI demo (contains LVGL, MIT licence:
                                         LVGL-9.3.0-LICENCE.txt)
grandma_arabic.h, include/               public headers

Each Cortex-M55 program comes as:
  NAME.elf       full program with symbols
  NAME.bin       raw ITCM image, load at 0x00000000 (vector table first)
  NAME_mram.bin  raw MRAM image, load at 0x28000000 (read-only data, .data initial values)
  NAME.hex       both regions with their addresses (Intel HEX)
The memory map follows the documented G2 model (see HARDWARE_COMPATIBILITY.md).
tools/run_m55.sh checks that the two .bin images, loaded at those addresses in
QEMU, give exactly the same output as the .elf.

These programs are test images for emulators. They are not G2 firmware and must
not be flashed to a device. Fonts built into the libraries: Noto Sans Arabic and
Noto Sans, SIL Open Font License 1.1 (OFL-fonts.txt).
SHA256SUMS lists the hash of every file here.
