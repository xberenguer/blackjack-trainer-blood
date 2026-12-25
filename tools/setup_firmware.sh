#!/usr/bin/env bash
# Provision ARM64 CI in a fresh runner directory. No board or user data.
set -euo pipefail
umask 077
tools=${BLOOD_ESP_TOOLS:?Set BLOOD_ESP_TOOLS to a new absolute directory}
[[ "$tools" = /* && "$(uname -sm)" = "Linux aarch64" ]]
mkdir -- "$tools"
download() {
  local url=$1 path=$2 digest=$3
  curl --fail --location --proto '=https' --retry 3 --max-time 300 "$url" -o "$path"
  printf '%s  %s\n' "$digest" "$path" | sha256sum -c -
}
export RUSTUP_HOME="$tools/rust"
rustup toolchain install 1.93.0 --no-self-update --profile minimal
download https://github.com/esp-rs/rust-build/releases/download/v1.97.0.0/rust-1.97.0.0-aarch64-unknown-linux-gnu.tar.xz \
  "$tools/esp.tar.xz" dc6efa8906849608497c2ffb3d6a9466588835a79b5e8886c229de133640945c
download https://github.com/espressif/crosstool-NG/releases/download/esp-2021r2-patch5/xtensa-esp32s3-elf-gcc8_4_0-esp-2021r2-patch5-linux-arm64.tar.gz \
  "$tools/gcc.tar.gz" b218c11122e5565b6442376ebd21a652abdfcbf90981afa3e177ce978710225d
lld=lib/rustlib/aarch64-unknown-linux-gnu/bin/rust-lld
mkdir "$tools/packages" "$tools/stage"
tar -xf "$tools/esp.tar.xz" -C "$tools/stage" --wildcards "*/rustc/$lld"
install -Dm700 "$tools"/stage/rust-nightly-*/rustc/"$lld" "$tools/esp/$lld"
tar -xf "$tools/gcc.tar.gz" -C "$tools/packages"
python3 -B tools/check_tools.py --requirements > "$tools/esptool-requirements.txt"
python3 -m venv "$tools/env"
"$tools/env/bin/python" -m pip install -r "$tools/esptool-requirements.txt"
python3 -B tools/check_tools.py --tests

# Only fetch the four source inputs, license and public factory image. The
# packager keeps the verified blank 64 KiB prefix and discards the original app.
python3 -B tools/web.py inputs "${SUPPLIED:?Set SUPPLIED to a new directory}"
mkdir -p "$SUPPLIED/docs/licenses"
download https://raw.githubusercontent.com/xberenguer/blackjack-trainer/60b75ea58fa9351d547349acd54545d49a634e3b/docs/licenses/esp-hal-LICENSE-APACHE \
  "$SUPPLIED/docs/licenses/esp-hal-LICENSE-APACHE" 2bf4fe1a37e545c3b4f7bfaa2326c99f153af32ef8d112fbaa4bff7fb2a575bd
download https://github.com/xberenguer/blackjack-trainer/releases/download/v0.12.24/blackjack-sticks3-install.bin \
  "$tools/stock.bin" f32d810afb4d8318afd95eaf65248cbd80cb03457433eaa600f27a3c35ebc89a
