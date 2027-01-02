# Soundbox

Children's synthesizer (7 years old) on ESP32-S3: 4 knobs, mode switch, round GC9A01 screen, MAX98357A amplifier.
Two modes: classic waveforms, and XOR of three square oscillators.

**Hardware status:** no real board has run this code yet. Simulation is the only evidence. Update this line when that changes.

## Where to look

| Question | File |
|---|---|
| Purpose, parts, project plan | `DESIGN.md` (its code layout in 10.3 is the initial proposal, not the code) |
| Code structure, tasks, reasons for choices | `docs/architecture.md` |
| Simulators, scenario language, hardware test results | `docs/simulator.md` |
| From a change to the board, CI | `docs/deployment.md` |
| Wiring, soldering, battery safety | `docs/pinout.md` |
| Parts, values, purchase status (only list) | `docs/bom.md` |

Skills: `/verify` (all checks), `/sound-change` (sound, controls or screen), `/firmware` (ESP-IDF, QEMU, flash).

## Commands

- Build and test: `cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build -j4 --output-on-failure`
- Firmware tasks without a board (needs ESP-IDF v5.5.7): `tools/fw-sim.sh linux` and `tools/fw-sim.sh qemu`.
- ESP-IDF in a cloud session: `tools/setup-idf.sh`.

## Rules

- Documents are in French; code, comments, commits and skills are in English.
- `dsp/` and `app/` are portable C17: no ESP-IDF, no allocation, no blocking, `float` only (no double FPU).
  Hardware access goes only through `app/include/sb_hal.h`.
- Check a sound change with a scenario and `expect` lines, not by listening. Never use `update-golden`
  to hide an unexpected difference: explain the difference first.
- A green simulator does not validate the hardware. Say so when a result depends on it.
- Pins are in `firmware/main/board_config.h`, `docs/pinout.md` and `docs/images/cablage.svg`: change all,
  then run `node tools/render-wiring.js` to update the PDF.
- A change of `sb_hal_t` affects four implementations: `hal_esp.c`, `hal_sim.c`, `sim/main.c`, `sim/live.c`.
- Flash memory: only the supervisor task writes, rarely. A write stops both cores and can disturb the sound.
- Keep the documents true: update them in the same commit as the code.
