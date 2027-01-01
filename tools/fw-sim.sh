#!/usr/bin/env bash
# Runs the firmware tasks without a board: tools/fw-sim.sh linux|qemu [idf.py options]
# Needs an active ESP-IDF environment (. $IDF_PATH/export.sh).
set -euo pipefail
cd "$(dirname "$0")/.."
kind=${1:?linux or qemu}; shift
build=$PWD/build-fw-$kind log=$PWD/build-fw-$kind/sim.log
options=(-C firmware -B "$build" -D SDKCONFIG="$build/sdkconfig")

case $kind in
  linux)
    IDF_TARGET=linux idf.py --preview "${options[@]}" -D SDKCONFIG_DEFAULTS=sdkconfig.linux "$@" build
    run=("$build/soundbox.elf") ;;
  qemu)
    idf.py "${options[@]}" -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.qemu" "$@" build
    (cd "$build" && python -m esptool --chip esp32s3 merge_bin --fill-flash-size 8MB -o flash.bin @flash_args >/dev/null)
    # icount: virtual time advances 4 ns per instruction. Results repeat and do not depend on the PC.
    run=(qemu-system-xtensa -M esp32s3 -drive "file=$build/flash.bin,if=mtd,format=raw" -nographic -no-reboot -icount "shift=2,sleep=off") ;;
  *) echo "unknown: $kind" >&2; exit 2 ;;
esac

"${run[@]}" </dev/null >"$log" 2>&1 & pid=$!
for _ in $(seq 120); do kill -0 $pid 2>/dev/null || break; sleep 1; done
if kill $pid 2>/dev/null; then echo "TIMEOUT after 120 s"; fi
wait $pid 2>/dev/null || true
grep -aE '^(cpu|step|ok|FAIL|info|SIM)|assert|Guru|watchdog' "$log" || tail -20 "$log"
grep -aq '^SIM PASS' "$log"
