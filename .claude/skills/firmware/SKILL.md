---
name: firmware
description: Set up ESP-IDF, build, simulate, flash or debug the ESP32-S3 firmware of the soundbox. Use for work in firmware/, for QEMU or FreeRTOS simulation, CPU or stack questions, the hardware test, or results from the real board.
---

# Firmware

Full procedure, flashing included: `docs/deployment.md`. Tasks: `docs/architecture.md`.

## Environment

- Check first: `idf.py --version` must give v5.5.7.
- Cloud session (only GitHub and PyPI reachable): run `tools/setup-idf.sh` in the background
  (about two minutes), then source the `env.sh` that it prints, in each new shell.
- User's computer: official ESP-IDF installation.

## Build and simulate

| Goal | Command |
|---|---|
| FreeRTOS tasks on the PC | `tools/fw-sim.sh linux` |
| Real binary, two cores, stack margins, CPU estimate | `tools/fw-sim.sh qemu` |
| Application, as in CI | `idf.py -C firmware build` |
| Hardware test | command in `docs/deployment.md`, without `flash monitor` |

Full log of a simulation: `build-fw-linux/sim.log` or `build-fw-qemu/sim.log`.

## Traps

- QEMU has no I2S and no ADC. `hal_sim.c` replaces `hal_esp.c`: the real drivers are only compiled.
- QEMU hangs at start-up if the USB console is enabled: keep the options of `sdkconfig.qemu`.
- CPU values from QEMU are optimistic (one instruction per cycle).
- A stack overflow can corrupt another task without a message: trust the stack-margin check.
- After a change of ESP-IDF installation, delete the `build*` directories: they keep the old paths.
- `sdkconfig` files are generated. Change `firmware/sdkconfig.*` in git, then delete the build directory.
- The ESP-IDF version is in `tools/setup-idf.sh`, `.github/workflows/ci.yml` and the documents: change all.

## Real board

A cloud session cannot flash. Give the user the commands from `docs/deployment.md` and ask for the serial output.
First power-on: hardware test before the application. Main power switch off before the ESP32 USB is connected.
Compare the output with the table in `docs/simulator.md`. When a result is known, record it in the documents
and correct the hardware status in `CLAUDE.md` and `README.md`.
