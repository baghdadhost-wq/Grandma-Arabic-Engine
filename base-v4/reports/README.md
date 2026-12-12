# reports/
The report documents live at the project root (README, MASTER_REQUIREMENTS,
TEST_RESULTS, MEMORY_USAGE, MEMORY_USAGE_STACK, PERFORMANCE_RESULTS, and the
others listed in README.md). v3 report documents are in ../history/v3/.

`v4/` holds the raw outputs those documents quote: test runs on QEMU and
Renode, Cortex-M55 sizes per module and per font, static stack analysis for v3
and v4, linker memory usage, the v3/v4 benchmark, Valgrind, TSan and cppcheck.
`tools/build_all.sh` writes a fresh log per tier to `<out>/<tier>.log` and a summary to `<out>/summary.txt`.
