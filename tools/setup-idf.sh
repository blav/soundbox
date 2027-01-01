#!/usr/bin/env bash
# Installs ESP-IDF for a machine that reaches GitHub and PyPI but not *.espressif.com,
# such as a Claude Code cloud session (Linux, root). Then: . $SB_IDF_DIR/env.sh
# On a normal computer, use the official ESP-IDF installer instead.
set -euo pipefail
version=v5.5.7 # keep equal to the container tag in .github/workflows/ci.yml
bsp=850ee485e9b03c32bc2a2bbc433dbfe98c132a6d
iot=f82233e6fe27fcfa324c89f9f3e58c32abfd2818
dir=${SB_IDF_DIR:-$HOME/esp/soundbox-idf}
export IDF_TOOLS_PATH=$dir/tools IDF_PYTHON_CHECK_CONSTRAINTS=no
mkdir -p "$dir"
log=$dir/setup.log # the download progress is long
exec 3>&1 >"$log" 2>&1
trap '[ $? = 0 ] || { echo "FAILED, end of $log:"; tail -c 1500 "$log"; } >&3' EXIT
say() { echo "$*" >&3; }

say "1/4 ESP-IDF $version sources"
command -v apt-get && apt-get install -y libbsd-dev libslirp0 libpixman-1-0 libgcrypt20

[ -f "$dir/idf/.done" ] || {
  rm -rf "$dir/idf"
  git clone -q --depth 1 -b $version --recursive --shallow-submodules -j4 https://github.com/espressif/esp-idf "$dir/idf"
  touch "$dir/idf/.done"
}
say "2/4 compiler and QEMU"
python3 "$dir/idf/tools/idf_tools.py" install --targets esp32s3
python3 "$dir/idf/tools/idf_tools.py" install qemu-xtensa

say "3/4 Python packages"
# The official script also queries dl.espressif.com and waits for its time-outs: PyPI has everything.
short=${version#v}; short=${short%.*}
venv=$IDF_TOOLS_PATH/python_env/idf${short}_py$(python3 -c 'import sys; print("%d.%d" % sys.version_info[:2])')_env
python3 -m venv "$venv"
echo "$short" >"$venv/idf_version.txt"
"$venv/bin/python" -m pip install -q -r "$dir/idf/tools/requirements/requirements.core.txt"

say "4/4 components"
# Sources of the managed components, in place of components.espressif.com.
fetch() { # repository commit path
  [ -d "$dir/components/${3##*/}" ] && return
  rm -rf "$dir/checkout"
  git init -q "$dir/checkout"
  git -C "$dir/checkout" fetch -q --depth 1 --filter=blob:none "https://github.com/espressif/$1" "$2"
  git -C "$dir/checkout" sparse-checkout set "$3"
  git -C "$dir/checkout" -c remote.origin.url="https://github.com/espressif/$1" -c remote.origin.promisor=true checkout -q FETCH_HEAD
  mkdir -p "$dir/components"
  mv "$dir/checkout/$3" "$dir/components/"
  rm -rf "$dir/checkout"
}
fetch esp-bsp $bsp components/lcd/esp_lcd_gc9a01
fetch esp-iot-solution $iot tools/cmake_utilities

cat >"$dir/env.sh" <<ENV
export IDF_TOOLS_PATH="$IDF_TOOLS_PATH" IDF_PYTHON_CHECK_CONSTRAINTS=no
export IDF_COMPONENT_MANAGER=0 SB_COMPONENTS_DIR="$dir/components" # read by firmware/CMakeLists.txt
. "$dir/idf/export.sh" >/dev/null
ENV
say "Ready: . $dir/env.sh"
