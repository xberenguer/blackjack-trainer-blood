# App-only installation on a paired StickS3

This offline Linux tool targets one physically identified M5Stack StickS3 with the unmodified official xberenguer/blackjack-trainer **v0.12.24** already installed. It cannot perform initial setup, migrate another layout or update an existing Blood app. A USB identifier alone cannot establish the board model. Check the board label and your trusted pairing record before using it. Never use these commands on another product, a launcher or a multigame setup.

**Every command that connects resets the running session.** Finish play first. Use stable power and a reliable USB data cable. Close other serial clients and keep the board connected. The installation rewrites a single application slot. A disconnect can leave it unable to boot until recovery. The install and restore commands have been tested with synthetic flash. The verify command also passed on the paired physical board. The private installation used a separate deployment script with a full backup and readback. See [hardware validation](Validation.md).

The port version is **v1.0.1**. Verify that the application descriptor is `1.0.1-blood` and the image matches [the release lock](../release.lock.json). The stock firmware baseline retains its upstream version number. Do not use the upstream app or installer hash for the Blood application.

## Prepare

Use the [toolchain guide](Toolchain.md) to set the environment and complete a verified local build. Run commands from the directory containing `package.blood`. Use your normal account with read/write access to the specific serial port, `udevadm` on PATH and the private Python environment containing esptool 4.9.0. Custom esptool configuration files are rejected.

Run the synthetic tests first. They use generated files and an in-memory flash model. They never connect to a device.

```bash
PY="$BLOOD_ESP_TOOLS/env/bin/python"
"$PY" -B test/install.py -v
(cd "$BLOOD_DEVICE_OUT" && sha256sum -c blood.sha256)
```

Set these shell variables from independent trusted records. Keep the values local.

- `PORT` is the exact absolute `/dev/serial/by-id/` link for this board. A raw tty name or wildcard is rejected.
- `MAC` is the paired factory MAC address as six colon-separated byte pairs.
- `IMAGE_SHA` is the 64-digit SHA-256 of `blood.bin` from the reviewed build. Retain it separately. Never substitute the ELF or stock application digest.

The following Bash arrays avoid repeating sensitive identifiers. The board argument confirms your physical model check.

```bash
pair=(--board sticks3 --port "${PORT:?Set PORT}" --mac "${MAC:?Set MAC}" --sha256 "${IMAGE_SHA:?Set IMAGE_SHA}")
artifacts=(--image-dir "$BLOOD_DEVICE_OUT" --bank "$BUILD/bank.bin")
```

## Install and verify

**Only run install if you intend to replace the stock app.** There is no additional interactive prompt.

```bash
"$PY" -B tools/install.py install "${pair[@]}" "${artifacts[@]}"
```

1. Before USB access, the installer checks the expected build digest, ELF, image descriptor and checksum, exported functions, embedded bank, segment layout and memory limits.
2. It matches the by-id link, Espressif USB 303a:1001, USB serial and chip MAC on one exclusive connection. It requires ESP32-S3-PICO-1, 8 MiB of embedded flash, 8 MiB of PSRAM, a detected 8 MiB flash chip, unrestricted ROM, zero security flags and flash encryption counter, and disabled secure boot and encryption.
3. It checks the padded bootloader, complete partition sector, OTA metadata and the 3,390,432-byte stock app against v0.12.24 fingerprints. Stock app SHA-256 is `c145e3d12a5a49bfdc915745d611f1fbb0a141d477ee78e3d39584b8c4e74e0c`. The sole app0 range is `[0x10000, 0x610000)`.
4. Two matching 8 MiB reads are saved under `~/.local/state/bj-blood-sticks3/` in a new private per-device transaction directory. The tool reconstructs the original flash from the planned image and rollback sectors, synchronizes the files to disk and checks them again before programming. Keep the **install directory, printed original SHA-256 and Blood image SHA-256**. Never commit or publish these files or console logs. Preserve a separate secure copy of the recovery set. The tool reserves 8 GiB of free space plus 128 MiB for transaction files.
5. Only the app at `0x10000` through its last occupied 4 KiB sector is programmed. Normal sector programming erases and rewrites the target sectors. The installer supplies the original tail of the final sector. It issues no separate erase command, never erases the whole chip and leaves all other sectors alone. The full 8 MiB readback must match the plan before the tool requests a restart.

After the board restarts and the same by-id link returns, inspect boot and controls separately. For another read-only flash comparison after boot, run the following. It resets the session, checks the release layout and compares the installed app bytes to your verified local build. It does not write flash or establish that the display, audio or controls work.

```bash
"$PY" -B tools/install.py verify "${pair[@]}" "${artifacts[@]}"
```

## Restore the original app

Use the original **install** transaction directory as an absolute path in `INSTALL_DIR`. Set `ORIGINAL_SHA` to the saved full 8 MiB original SHA-256. Keep `IMAGE_SHA` set to the Blood app digest used for installation. Recovery uses `flash.bin`, `flash-copy.bin`, `app.bin`, `rollback.bin` and `plan.json` from that directory. The live board must match the recorded installation. Changed data outside the original programming window blocks automatic rollback, including any changed saves.

```bash
recovery=(--restore-from "${INSTALL_DIR:?Set INSTALL_DIR}" --backup-sha256 "${ORIGINAL_SHA:?Set ORIGINAL_SHA}")
"$PY" -B tools/install.py restore "${pair[@]}" "${recovery[@]}"
```

Each recovery set is tied to its own image digest and original backup. If restoring a previous transaction, recreate the `pair` array with that transaction’s `IMAGE_SHA` first. Only the exact recorded pre-release `0.12.24-blood` digest is accepted as a legacy recovery input. New images must have the current descriptor.

This makes a fresh paired backup of the current state, rewrites only the original app sectors and verifies the full flash against the saved original before requesting a reset.

If interrupted, preserve the transaction and leave the board powered. An error can leave it in download mode. Do not run an erase or a full installation. Try the ordinary restore command with the verified install backup. If every 256-byte page in the affected window matches the original, the planned app or an erased page, restore reports the observed full SHA-256 and stops. Any unknown page requires manual review. Only after independently reviewing that specific interrupted transaction, repeat the restore command with `--interrupted-sha256` followed by the reviewed 64-digit full flash hash. This binds recovery to that exact partial state. It cannot override the original backup, device pairing, security, capacity or outside-range checks. If any of those checks fail, stop for manual review.
