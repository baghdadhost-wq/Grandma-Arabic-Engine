# emulator-changes/ (v4 status)

No emulator values were changed to make a test pass. The only board choices are in ../arm_target/renode/g2_m55.repl and ../arm_target/m55/ (link script): memory sizes from G2-Hardware-Bench, which are documented but not measured on a device. The emulated speed is not used as a result; CPU work is reported as executed instructions.

---
_The text below is the v3 note, kept unchanged; v3 documents it refers to are in ../history/v3/._

# emulator-changes/
Local corrections to the emulator are recorded here, each with: previous value,
new value, reason, source, confidence, and test-before/after. None yet — the
emulator/repo were not available this session. Template in HARDWARE_AUDIT.md.
