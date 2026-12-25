# Waveshare ESP32-S3-Touch-AMOLED-1.75C

The round build shares the Blood game logic and adds a 466 × 466 renderer, two-button controls and board drivers. Use the large left button to cut and the small right button to move the cut. Touch stays disabled. The initial palette is black with red backs.

## Build offline

Follow the [toolchain setup](../docs/Toolchain.md) and use the same authorized v0.12.24 source directory in `SUPPLIED`. Run these commands from the repository root. The first two need only Python and a host C compiler with the requested sanitizer support.

```bash
python3 -B waveshare/test/run.py
python3 -B waveshare/test/run.py --sanitize
export WAVESHARE_OUT="$BLOOD_ESP_TOOLS/waveshare175c"
bash waveshare/build.sh
python3 -B waveshare/prepare.py --check "$WAVESHARE_OUT/game"
python3 -B tools/check_link.py --waveshare
```

Use `bash waveshare/build.sh --host` for the WebAssembly build alone. The link audit requires the complete build. The driver tests simulate the panel, buses, audio, buttons, PSRAM boundaries and frame transfers. They cannot confirm physical display quality or sound.

Keep `WAVESHARE_OUT` private and outside the repository. The wrapper creates `game/` for the adapted compiler inputs, `build/` for the host module, bank and intermediate files, and `firmware/` for the linked application. After changing sources, choose a fresh output directory. The wrapper checks the generated inputs before reuse.

**No flashing is performed.** The app-only `firmware/blood.bin` assumes an ESP32-S3R8 with 8 MiB PSRAM, 32 MiB DIO flash and a Blackjack partition at `0x200000` of size `0x570000`. The image verifier checks the file. It cannot establish the attached board's identity, security settings or partition map. Do not use the StickS3 installer on this board.
