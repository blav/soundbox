---
name: sound-change
description: Change or diagnose the sound, the knob behaviour or the screen of the soundbox with simulator scenarios. Use for new sounds, frequency ranges, waveforms, clicks, aliasing, volume, control filtering or display drawing.
---

# Change the sound, the controls or the screen

Scenario language and metrics: `docs/simulator.md`. Signal path: `docs/architecture.md`.

1. Describe the wanted behaviour in a scenario first, with `expect` lines. Use a draft on standard input:

       printf 'duration 2\nset 0 mode xor\nset 0 volume 1\nset 0 a 90hz\nset 0 b 97hz\nshot 1 ui\nexpect peak 0.5 2 0.2 0.85\n' \
         | ./build/soundbox-sim -o out -

   It writes `out/stdin.wav` and `out/stdin-ui.png`. Look at the PNG after a screen change.
2. Edit:
   - sound: `dsp/sb_engine.c`; ranges, gain and limits: `dsp/include/sb_engine.h`
   - knobs and switch: `app/sb_controls.c`
   - screen: `app/sb_ui.c` (pure function, drawn by strips)
3. Keep a useful scenario in `tests/scenarios/NAME.txt`. CMake finds it by itself.
4. Run ctest. A `reference` or `image` failure means that an existing sound or screen changed:
   - not intended: correct the code;
   - intended: `cmake --build build --target update-golden`, review `git diff --stat tests/golden`,
     and explain the change in the commit message.
   A new scenario also needs `update-golden` once.
5. CPU cost: run `tools/fw-sim.sh qemu` and read the `cpu:` lines (optimistic estimate), see `/firmware`.

Traps:
- `expect` needs `duration` before it, and `shot` lines must be in time order.
- A knob has a dead band: the pitch after a movement can be 1.6 % away from the target.
- Maximum level protects a child's hearing: do not increase `SB_MAX_GAIN` without the user's agreement.
- Send the WAV file to the user: taste is their decision, `expect` only proves the technical part.
