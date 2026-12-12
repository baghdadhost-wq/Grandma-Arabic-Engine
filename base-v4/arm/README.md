# arm/ (v4 status)

v4 ARM outputs are built by ../tools/build_all.sh into out/dist/: cortex-m55/libgrandma_arabic.a, grandma_arabic_demo.elf/.bin, grandma_arabic_lvgl_demo.elf/.bin, and arm-linux-gnueabihf/libgrandma_arabic.a. See ../ARM_COMPATIBILITY.md.

---
_The text below is the v3 note, kept unchanged; v3 documents it refers to are in ../history/v3/._

# arm/
ARM build outputs live in ../build-arm (and ../prebuilt). Rebuild with
../BUILD_INSTRUCTIONS.md. Artifacts: libgrandma_arabic-armcm4.a, Cortex-M object
files, gae_firmware_demo.elf/.bin, gae_tests_arm (run under qemu-arm).
