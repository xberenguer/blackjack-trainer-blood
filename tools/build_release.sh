#!/usr/bin/env bash
# Reproduce the release from a clean Git checkout. Never write to hardware.
set -euo pipefail
umask 077
test -z "$(git status --porcelain)"
out=${1:?Provide a new directory outside the checkout}
stock=${2:?Provide the verified public StickS3 installation image}
[[ "$(realpath -m -- "$out")/" != "$PWD/"* ]]
mkdir -- "$out"
out=$(realpath "$out")
export BUILD="$out/host" BLOOD_DEVICE_OUT="$out/stick" WAVESHARE_OUT="$out/round"
export PYTHONDONTWRITEBYTECODE=1
python3 -B tools/check_tools.py --tests
bash build.sh
python3 -B tools/check_release.py
python3 -B tools/check_link.py
bash waveshare/build.sh
python3 -B tools/check_link.py --waveshare
blood --db "$BUILD/db" test --release
python3 -B test/board/run.py --sanitize
python3 -B waveshare/test/run.py --sanitize
"$BLOOD_ESP_TOOLS/env/bin/python" -B test/install.py
python3 -B test/test_firmware_release.py
python3 -B tools/firmware_release.py --stock "$stock" --stick "$BLOOD_DEVICE_OUT/blood.bin" \
  --waveshare "$WAVESHARE_OUT/firmware/blood.bin" --out "$out/release"
python3 -B tools/firmware_release.py --verify "$out/release"
(cd "$out/release" && sha256sum --strict -c SHA256SUMS)
