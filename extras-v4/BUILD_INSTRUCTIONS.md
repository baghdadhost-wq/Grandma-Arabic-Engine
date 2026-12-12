# BUILD_INSTRUCTIONS

## Prerequisites
- Desktop: CMake >= 3.10 and a C99 compiler (gcc/clang).
- ARM (optional): `arm-none-eabi-gcc` (bare metal) and/or
  `arm-linux-gnueabihf-gcc` + `qemu-arm-static` (to run the suite on ARM).
- Python 3 (only to regenerate `arabic/gae_arabic_tables.h`; the generated file
  is already committed).

## 1. Desktop build + tests
```
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j
ctest --output-on-failure        # or: ./gae_tests
./gae_sim "جامعة النهرين 2025"
```
Outputs: `libgrandma_arabic.a`, `gae_sim`, `gae_tests`, `gae_smoke`.

## 2. ARM bare-metal static library (Cortex-M4)
```
ARMCC=arm-none-eabi-gcc
mkdir -p build-arm/obj
for f in src/*.c lvgl/gae_lvgl.c; do
  $ARMCC -mcpu=cortex-m4 -mthumb -ffreestanding -Os \
    -ffunction-sections -fdata-sections -Iinclude -Iarabic -Ilvgl \
    -c "$f" -o build-arm/obj/$(basename ${f%.c}).o
done
arm-none-eabi-ar rcs build-arm/libgrandma_arabic-armcm4.a build-arm/obj/*.o
arm-none-eabi-size -t build-arm/obj/*.o
```
CMake alternative:
```
cmake -S . -B build-arm -DCMAKE_TOOLCHAIN_FILE=toolchain-arm-none-eabi.cmake
cmake --build build-arm --target grandma_arabic
```

## 3. Bare-metal firmware-style ELF + BIN
```
arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -ffreestanding -nostdlib -Os \
  -ffunction-sections -fdata-sections -Wl,--gc-sections \
  -Iinclude -Iarabic -Ilvgl -T arm_target/link.ld \
  arm_target/startup.c arm_target/demo.c src/gae_*.c \
  -o build-arm/gae_firmware_demo.elf
arm-none-eabi-objcopy -O binary build-arm/gae_firmware_demo.elf build-arm/gae_firmware_demo.bin
```
This BIN is a **demonstration image for GAE only** (vector table + engine). It
is not a device firmware and is not meant to be flashed to any product.

## 4. Run the test suite on ARM instructions (qemu)
```
arm-linux-gnueabihf-gcc -std=c99 -O2 -static -Iinclude -Iarabic \
  src/gae_*.c tests/test_all.c -o build-arm/gae_tests_arm
qemu-arm-static build-arm/gae_tests_arm      # 33/33
```

## Build-time options
- `-DGAE_MAX_CPS=N` : max code points per convenience-API call (default 512).
  Lower it to shrink RAM; the low-level caller-buffer API has no such limit.
- `-DGAE_WITH_LVGL` : compile the lv_* bindings in `lvgl/gae_lvgl.c`
  (requires LVGL 9.3 on the include path). Off by default.
