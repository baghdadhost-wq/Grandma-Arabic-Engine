# emulator/ (v4 status)

v4 uses QEMU 8.2 (mps3-an547, Cortex-M55) and Renode 1.17.0. The Renode board file is ../arm_target/renode/g2_m55.repl and the run scripts are ../tools/run_m55.sh and ../tools/run_renode.sh. Both emulators are limited to the documented G2 memory map; nothing was enlarged. Results: ../TEST_RESULTS.md.

---
_The text below is the v3 note, kept unchanged; v3 documents it refers to are in ../history/v3/._

# emulator/
Intended for the Renode + Blackwall emulator setup. Empty: no emulator toolchain
is available in this session (Renode/.NET/mono/qemu-system absent) and the bench
repo is unreachable. See ../HARDWARE_AUDIT.md (honest 25-component status).
