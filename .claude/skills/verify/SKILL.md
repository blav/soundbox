---
name: verify
description: Run every check of the soundbox project and report what passed, failed or did not run. Use before a commit, push or merge, or when asked whether the project works.
---

# Verify the project

1. Host (always):
   `cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build -j4 --output-on-failure`
   - Linux packages: `ninja-build libsdl2-dev`. Without SDL2 the `live` test is absent: say so.
   - If clang has no sanitizer runtime (link error on `libclang_rt.asan`), configure with `-DCMAKE_C_COMPILER=gcc`.
2. Firmware, if `firmware/`, `app/` or `dsp/` changed and `idf.py` is available (see `/firmware`):
   `tools/fw-sim.sh linux` and `tools/fw-sim.sh qemu`. They can run in parallel.
   `hal_esp.c` is not in these builds: after a change there, also build the application and the hardware test.
3. If ESP-IDF is not installed, CI does step 2, but only for a pull request or `main`. Check it:
   `gh api "repos/{owner}/{repo}/actions/runs?head_sha=$(git rev-parse HEAD)" --jq '.workflow_runs[]|[.id,.status,.conclusion]|@tsv'`

Report each step as passed, failed (with its output) or not run (with the reason).
Never skip a test, widen a tolerance or update a reference only to get a pass.
State that the real board is not validated, unless the user gives results from it.
