#!/usr/bin/env bash
# Install the pinned ARM64 Linux host compiler in a fresh directory.
set -euo pipefail
umask 077
dest="${1:?Pass a fresh directory for the Blood compiler}"
test "$(uname -sm)" = 'Linux aarch64'
mkdir -- "$dest"
dest="$(realpath "$dest")"
archive="$dest/blood.tar.gz"
curl --fail --location --proto '=https' --retry 3 --max-time 240 \
    https://github.com/anomalyco/blood/releases/download/v0.0.22/blood-0.0.22-linux-arm64.tar.gz \
    --output "$archive"
echo "2a40114ff137097ea3910351f8859762712af567d5d4387ccf92ed15071da468  $archive" | sha256sum -c -
tar -xzf "$archive" -C "$dest"
rm -- "$archive"
PATH="$dest:$PATH" python3 -B "$(dirname "$0")/check_tools.py" --host --tests
