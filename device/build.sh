#!/usr/bin/env bash
# Build only. This script never selects a serial device or writes flash.
set -euo pipefail
umask 077
ulimit -c 0
if (( $# < 2 )); then
    echo "usage: $0 BANK.bin|- APP.c|.o ... [RUNTIME.c|.o ...]" >&2; exit 2
fi
here=$(realpath "$(dirname "$0")")
root=$(realpath "$here/../..")
prefix=${CROSS_COMPILE:-"$root/.local/packages/xtensa-esp32s3-elf/bin/xtensa-esp32s3-elf-"}
python=${ESPTOOL_PYTHON:-"$root/.local/env/bin/python"}
out=${BLOOD_DEVICE_OUT:-"$root/.local/port-device"}
mkdir -p "$out"
out=$(realpath "$out")
tmp=$(mktemp -d "$out/build-XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
export TMPDIR="$tmp" SOURCE_DATE_EPOCH=0 PYTHONDONTWRITEBYTECODE=1
if [[ "$1" = - ]]; then
    nice -n 10 "$python" -B "$here/bank.py" "$tmp/device_bank.bin"
else
    cp -- "$1" "$tmp/device_bank.bin"
fi
shift
inputs=()
for input in "$@"; do inputs+=("$(realpath -e "$input")"); done
cd "$tmp"
cc=(nice -n 10 "${prefix}gcc" -Os -std=c11 -ffreestanding -fno-builtin -fno-common
    -fno-stack-protector -fno-tree-loop-distribute-patterns -mtext-section-literals
    -mlongcalls -ffunction-sections -fdata-sections -Wall -Wextra -I"$here/.." -I"$here"
    -I"${BLOOD_HEADER_DIR:-$root/.local/port-build}")
"${cc[@]}" -Werror -c "$here/boot.S" "$here/cpu.c" "$here/psram.c" "$here/board.c" "$here/audio.c" "$here/platform.c"
objs=()
for input in "${inputs[@]}"; do
    case "$input" in
        *.c|*.S)
            obj="user-${#objs[@]}.o"
            "${cc[@]}" -c "$input" -o "$obj"
            objs+=("$obj");;
        *.o|*.a) objs+=("$input");;
        *) echo "unsupported input $input" >&2; exit 2;;
    esac
done
nice -n 10 "${prefix}gcc" -nostdlib -mlongcalls -Wl,--gc-sections,-Map,blood.map \
    -T "$here/sticks3.ld" -o blood.elf boot.o cpu.o psram.o board.o audio.o platform.o "${objs[@]}" -lgcc
"${prefix}nm" -n blood.elf >blood.sym
"${prefix}size" -A blood.elf
nice -n 10 "$python" -B -m esptool --chip esp32s3 elf2image --flash_freq 80m \
    --flash_mode qio --flash_size 8MB --elf-sha256-offset 0xb0 -o blood.bin blood.elf
nice -n 10 "$python" -B -m esptool --chip esp32s3 image_info --version 2 blood.bin >blood.info
nice -n 10 "$python" -B "$here/verify.py"
sha256sum blood.bin blood.elf >blood.sha256
for f in blood.{map,sym,elf,info,sha256,bin}; do mv -f "$f" "$out/"; done
echo "Verified app-only image at $out/blood.bin"
