#!/usr/bin/env bash
# Offline Waveshare build. Keep all generated files separate from the compact target.
set -euo pipefail
umask 077
ulimit -c 0
if (( $# > 1 )) || { (( $# == 1 )) && [[ $1 != --host ]]; }; then
    echo "usage: $0 [--host]" >&2
    exit 2
fi
here=$(realpath "$(dirname "$0")")
tools=$(realpath -m -- "${BLOOD_ESP_TOOLS:-$here/../../.local}")
out=$(realpath -m -- "${WAVESHARE_OUT:-$tools/waveshare175c}")
python3 -B "$here/prepare.py" --stage "$out"
export BLOOD_ESP_TOOLS="$tools" BUILD="$out/build" BLOOD_DEVICE_OUT="$out/firmware"
export BLOOD_DB="$BUILD/db" TMPDIR="$BUILD"
nice -n 18 bash "$out/game/build.sh" "$@"
