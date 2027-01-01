# Soundbox

Children's synthesizer on ESP32-S3. Specification: `DESIGN.md`; wiring: `docs/pinout.md`;
harness and scenario language: `docs/simulator.md`. Documents are in French, code and comments in English.

- Build and test: `cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build -j4 --output-on-failure`
- Firmware tasks without a board (needs ESP-IDF v5.5.7): `tools/fw-sim.sh linux` and `tools/fw-sim.sh qemu`.
- `dsp/` and `app/` are portable C17: no ESP-IDF, no allocation, no blocking, `float` only (no double FPU).
  Hardware access goes only through `app/include/sb_hal.h`.
- Check a sound change with a scenario and `expect` lines, not by listening. Never use `update-golden`
  to hide an unexpected difference: explain the difference first.
- A green simulator does not validate the hardware. Say so when a result depends on it.
- Pins are in `firmware/main/board_config.h` and `docs/pinout.md`: change both.
