# Blood firmware tools on ARM64 Linux

Both ESP32-S3 targets use these tools. For the round board, use the [Waveshare build commands](../waveshare/README.md) after setup. Keep each target in its own private output directory.

Run commands in Bash from the directory containing `package.blood`. These steps build and test locally. They never open a serial port. An application image alone cannot restore a device.

## Use an existing installation

The following environment matches the tested layout. Adjust `BLOOD_BIN` and `BLOOD_ESP_TOOLS` for your installation. Use absolute paths. Keep the supplied source, compiler caches, banks and build output outside the repository.

```bash
umask 077
export BLOOD_BIN="$HOME/.local/share/blood-lightning-tools/bin"
export BLOOD_ESP_TOOLS="$(realpath -m ../.local)"
export RUSTUP_HOME="$BLOOD_ESP_TOOLS/rust"
export PATH="$BLOOD_BIN:$HOME/.cargo/bin:$PATH"
export RUSTUP_IO_THREADS=2
export SUPPLIED="$BLOOD_ESP_TOOLS/supplied"
export BUILD="$BLOOD_ESP_TOOLS/port-build"
export BLOOD_DEVICE_OUT="$BLOOD_ESP_TOOLS/port-device"
```

`build.sh` runs `blood` on PATH. The board test harness uses `CC` or defaults to `cc`. Leave `CROSS_COMPILE` and `ESPTOOL_PYTHON` unset for the layout below.

| Check | Scope |
| --- | --- |
| `python3 -B tools/check_tools.py --host` | Blood, its standard library store, Clang, wasm-ld and shell utilities |
| `python3 -B tools/check_tools.py --host --tests` | Host build and the C compiler for board tests |
| `python3 -B tools/check_tools.py` | Host and device builds |
| `python3 -B tools/check_tools.py --tests` | Both builds, the C test compiler, Node.js and Xtensa link inspection tools |

The checker reads installed files, loads the pinned LLVM library and runs local version and path queries. It does not install packages, inspect the source archive or compile anything. Use trusted installations. The recorded SHA-256 values in [check_tools.py](../tools/check_tools.py) identify individual binaries, libraries, the Blood store and the esptool image module. System tool versions are printed for comparison. A pass does not certify every dependency or prove device compatibility.

## Prepare a fresh tool directory

Use an empty private directory for `BLOOD_ESP_TOOLS` on a fresh setup. Set it in the first block before deriving the other paths. Check `df -h .` and `free -h` first. Allow 4 GiB for setup above an 8 GiB free-space reserve. Run builds one at a time.

The reference host was Linux aarch64 with glibc 2.43, Python 3.14.10, Bash, GNU coreutils, Clang and wasm-ld 23.1.7. Board tests used GCC 16.1.1 as `cc`. The link audit used Node.js 26.15.1. The installation steps also use rustup, uv 0.14.0, GNU tar, gzip and xz. Provision these from trusted sources. The rustup and uv preparation commands can use the network on a fresh machine. A fully offline run requires already provisioned tools and caches.

### WebAssembly profiles

The default local profile uses Clang and LLD 23.1.7. The Ubuntu 24.04 ARM64 jobs use Ubuntu Clang and LLD 18.1.3. When reproducing those jobs locally, set `export BLOOD_WASM_PROFILE=ubuntu-18.1.3` with the Ubuntu tools on your path. The two compiler versions produce different WebAssembly bytes. The release lock records one exact size and SHA-256 per profile and display. Both profiles require the same device images, ELF files and asset bank. The web deployment verifies the selected module before staging it.

### Blood

Obtain the Linux ARM64 distribution of [Blood](https://github.com/anomalyco/blood) 0.0.22, build `8172ba85`, store vintage `97d9c993`. Keep the complete distribution together, with `blood` and `std-store/` under `$BLOOD_BIN`. Verify it with the host check before invoking the package. Blood can try to fetch a different compiler when a project pin is missing. The executable SHA-256 is `48eceb493da93ef4e7f7da98d719229f9f99392cf71f19b779f6cab2501159de`. This is an installed-file hash. The [automated setup](../tools/setup_web.sh) also verifies the SHA-256 of the compressed official distribution.

### Host LLVM from Rust 1.93.0

For both device builds, install Rust 1.93.0 for the ARM64 Linux host to obtain its LLVM library. The build reads that library directly. The host WebAssembly build and Blood unit tests can skip this and the remaining device tool setup.

```bash
mkdir -p "$BLOOD_ESP_TOOLS"
rustup toolchain install 1.93.0 --no-self-update --profile minimal
"$RUSTUP_HOME/toolchains/1.93.0-aarch64-unknown-linux-gnu/bin/rustc" -vV
```

### ESP linker and Xtensa GCC

For both device builds, stage these two release archives in a private directory and set `ARCHIVES` to its absolute path. The first comes from [esp-rs/rust-build v1.97.0.0](https://github.com/esp-rs/rust-build/releases/tag/v1.97.0.0) and the second from [Espressif crosstool-NG esp-2021r2-patch5](https://github.com/espressif/crosstool-NG/releases/tag/esp-2021r2-patch5). The hashes below apply to the compressed archives. The block verifies both before extraction and refuses to replace an existing compiler.

```bash
(
  set -euo pipefail
  cd "${ARCHIVES:?Set ARCHIVES to the directory of trusted release archives}"
  sha256sum -c - <<'HASHES'
dc6efa8906849608497c2ffb3d6a9466588835a79b5e8886c229de133640945c  rust-1.97.0.0-aarch64-unknown-linux-gnu.tar.xz
b218c11122e5565b6442376ebd21a652abdfcbf90981afa3e177ce978710225d  xtensa-esp32s3-elf-gcc8_4_0-esp-2021r2-patch5-linux-arm64.tar.gz
HASHES
  lld=lib/rustlib/aarch64-unknown-linux-gnu/bin/rust-lld
  test ! -e "$BLOOD_ESP_TOOLS/esp/$lld"
  test ! -e "$BLOOD_ESP_TOOLS/packages/xtensa-esp32s3-elf"
  mkdir -p "$BLOOD_ESP_TOOLS/packages"
  stage=$(mktemp -d "$BLOOD_ESP_TOOLS/install-XXXXXXXX")
  tar -xf rust-1.97.0.0-aarch64-unknown-linux-gnu.tar.xz -C "$stage" --wildcards "*/rustc/$lld"
  install -Dm700 "$stage"/rust-nightly-*/rustc/"$lld" "$BLOOD_ESP_TOOLS/esp/$lld"
  tar -xf xtensa-esp32s3-elf-gcc8_4_0-esp-2021r2-patch5-linux-arm64.tar.gz -C "$BLOOD_ESP_TOOLS/packages"
  echo "Disposable linker staging directory $stage"
)
```

### Python image tools

Install esptool 4.9.0 and its twelve pinned dependencies in a fresh Python environment for image packaging. Run the full build check before removing the disposable staging directory.

```bash
python3 -B tools/check_tools.py --requirements > "$BLOOD_ESP_TOOLS/esptool-requirements.txt"
uv venv --python "$(command -v python3)" "$BLOOD_ESP_TOOLS/env"
uv pip install --python "$BLOOD_ESP_TOOLS/env/bin/python" -r "$BLOOD_ESP_TOOLS/esptool-requirements.txt"
python3 -B tools/check_tools.py
```

## Run the included tests offline

Blood unit tests and the [C board harness](../test/board/README.md) use local tools and synthetic inputs. They need no supplied archive or device. Run from the directory containing `package.blood`.

```bash
python3 -B tools/check_tools.py --host --tests
mkdir -p "$BUILD"
blood --db "$BUILD/db" test --release
python3 -B test/board/run.py
```

For v1.0.2, expect 17 passing Blood tests and two board harness PASS lines. The harness checks the eight-page audio queue during a simulated 104 ms draw, 56 clip boundaries, all 256 backlight input levels, button timing and study scheduling with and without external memory.

For an optional second board run with memory and undefined-behavior checks, use `python3 -B test/board/run.py --sanitize` with a compiler that provides both sanitizers. The [synthetic installer suite](../test/install.py) needs the esptool environment prepared above.

```bash
"$BLOOD_ESP_TOOLS/env/bin/python" -B test/install.py -v
```

The installer suite runs synthetic tests using an in-memory model. See [installation and recovery](Install.md) for the separate board procedure.

## Prepare the private bank and build offline

Set `SOURCE_ZIP` to the absolute path of the authorized v0.12.24 source ZIP. The [importer](../tools/source.py) verifies the archive hash and revision. Keep the extraction outside this source tree. [bank.py](../device/bank.py) reads the supplied asset and study data. The firmware build compiles no source code from that archive.

```bash
python3 -B tools/source.py "${SOURCE_ZIP:?Set SOURCE_ZIP}" "$SUPPLIED"
```

For the WebAssembly preview only, run the host build and compare its outputs to the recorded release.

```bash
bash build.sh --host
python3 -B tools/check_release.py --host-only
```

For a StickS3 image and the preview, run the full build and verification below. The generated checksum file is relative to the device output directory.

```bash
python3 -B tools/check_tools.py --tests
bash build.sh
(cd "$BLOOD_DEVICE_OUT" && sha256sum -c blood.sha256)
python3 -B tools/check_release.py --archive "$SOURCE_ZIP"
python3 -B tools/check_link.py
node test/board/preview.cjs "$BUILD"
```

[check_release.py](../tools/check_release.py) compares the supplied archive, WebAssembly module, asset bank, Xtensa executable and application image with [the release record](../release.lock.json). The current StickS3 image is 3,174,608 bytes with the descriptor `1.0.2-blood`. A deliberate source change can produce a new digest.

The [link audit](../tools/check_link.py) requires Node.js and the Xtensa binutils. It checks the source files, compiled object, linked code and image sections. Expect six Blood exports for this release, including `bj_study`. The board link includes `psram.o` for the study workspace. Two board-only calls to `audio_refill` replenish the audio queue while images and text are drawn. Keep the full build directory through verification, including the intermediate code, object, linker map and symbol listing.

### Study memory

A custom Expected results study uses a workspace of 135,168 32-bit words (528 KiB). The browser uses WebAssembly memory. On the StickS3, the board provides a buffer in external RAM (PSRAM). If that buffer is unavailable, the board can run the smaller fallback scheduler. A successful build or a passing fallback test cannot confirm PSRAM operation on a particular board. The full path reports `psram=1` and `study_full=1` during a custom run.

## Why two LLVM versions are required

Blood emits WebAssembly and 32-bit LLVM intermediate code. [lower.py](../lower.py) reads the user modules through native Rust 1.93.0's `libLLVM.so.21.1-rust-1.93.0-stable` (LLVM 21.1.8). It changes the target to `xtensa-none-elf` for the ESP32-S3, adapts per-thread storage to the single execution context and checks the exported functions and runtime calls. Espressif's `rust-lld` 21.1.3 then generates the Xtensa object. The stock host linker and the WebAssembly linker serve different targets.

[device/build.sh](../device/build.sh) links that object with the board code and the GCC 8.4.0 runtime `libgcc.a` using the Xtensa cross compiler. No Rust game or Rust standard library is linked into the device image. The full ESP Rust compiler, rust-src, ESP-IDF and partition tools are unnecessary here. Esptool packages an ESP32-S3 application. [verify.py](../device/verify.py) checks its layout, embedded bank and digests. This verification covers the files on disk. Hardware installation, boot and peripheral behavior require separate evidence.
