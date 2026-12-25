#!/bin/bash
# Offline build. No serial access.
set -euo pipefail
umask 077
cd "$(dirname "$0")"
export BLOOD_ESP_TOOLS="${BLOOD_ESP_TOOLS:-$PWD/../.local}"
out="${BUILD:-$BLOOD_ESP_TOOLS/port-build}"
mkdir -p "$out"
out="$(realpath "$out")"
export BLOOD_DEVICE_OUT="${BLOOD_DEVICE_OUT:-$BLOOD_ESP_TOOLS/port-device}"
export CROSS_COMPILE="${CROSS_COMPILE:-$BLOOD_ESP_TOOLS/packages/xtensa-esp32s3-elf/bin/xtensa-esp32s3-elf-}"
export ESPTOOL_PYTHON="${ESPTOOL_PYTHON:-$BLOOD_ESP_TOOLS/env/bin/python}"
export BLOOD_HEADER_DIR="$out"
export BLOOD_DB="${BLOOD_DB:-$out/db}"
blood_cmd=(blood --db "$out/db")
python3 -B device/bank.py "$out/bank.bin" "${SUPPLIED:-$BLOOD_ESP_TOOLS/supplied}"
"${blood_cmd[@]}" check
"${blood_cmd[@]}" build --release --emit cdylib --target wasm32-unknown-unknown --emit-header "$out/trainer.h" -o "$out/trainer.wasm"
if [[ ${1:-} == --host ]]; then exit 0; fi
ir=$(mktemp -d "$out/ir.XXXXXXXX")
trap 'rm -rf -- "$ir"' EXIT
"${blood_cmd[@]}" build trainer.main --target wasm32-unknown-unknown --release --emit ir -o "$ir"
python3 -B lower.py "$ir" "$out/blood.o"
bash device/build.sh "$out/bank.bin" app.c runtime.c "$out/blood.o"
