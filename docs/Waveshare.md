# Blackjack Trainer in Blood on Waveshare 1.75C

[Build the round app](../waveshare/README.md) · [Validation](Validation.md) · [Waveshare board guide](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75C)

The **ESP32-S3-Touch-AMOLED-1.75C** build requires a 466 × 466 CO5300 display, 32 MiB of flash and 8 MiB of PSRAM. Touch is disabled.

## Play

With both buttons at the top, tap **Left** to accept the cut. Tap it again to confirm the burn notice and deal.

| Action | Large left button · StickS3 Blue | Small right button · StickS3 Grey |
| --- | --- | --- |
| Opening cut | Accept | Move the cut |
| Player turn | Stand | Hit |
| Insurance | Confirm | Change choice |
| Finished hand | Continue | Review split hands or change the bet |
| Menu | Select | Next item |

A hold takes **0.85 seconds**. At the table, hold **Right** for the menu and legal double, split or surrender actions. Hold **Left** to cycle Off → Test → Coach → Guide. Press both together to submit a count answer.

At the opening cut, hold **Left** to choose 1, 6 or 8 decks. Hold **Right** for 100% volume, then 10% on the next hold. In **Settings → Sound → Volume**, hold **Left** to preview a deal.

## Display and startup

Waveshare starts with **black felt and red backs**. Only StickS3 randomizes colors at boot. In **Settings → Display → Colors**, tap Right to select a row and Left to cycle choices.

- **Background** offers black, blue, green and red.
- **Card back** offers gold, red, blue and charcoal.

Choose **Back** for brightness and 180° screen rotation. Restarting clears the session and restores defaults, including Fast speed and 20% volume.

## Installation limits

[Install Blackjack Trainer in Blood on Waveshare](https://xn--sg8hhb.ws/flasher/?project=blackjack-blood&device=waveshare175c) with desktop Chrome or Edge. The web flasher supports the factory layout only. See [browser installation](Install.md#install-from-your-browser).

**App-only image. Never use the StickS3 installer, erase the chip or replace the partition table.**

| Layout | Application slot | Write limit |
| --- | --- | --- |
| [Upstream v0.12.24 factory map](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/firmware/partitions-waveshare175c.csv) | `factory` at `0x200000`, size `0x600000` | The [upstream guide](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/WAVESHARE.md) limits the image to `0x570000` bytes to protect legacy data starting at `0x770000`. |
| Verified custom multiboot map | `blackjack` in OTA slot 0 at `0x200000`, size `0x570000` | Only `0x200000` through `0x76FFFF` belongs to Blackjack. |

A matching address alone is insufficient. The private installer accepts one multiboot map with Blackjack selected. It replaces the entire Blackjack slot, including padding, and preserves the loader, boot selection, other apps and data. That private multiboot tool is separate from the public factory-layout flasher.

Verify the board, chip, memory, security settings, partition table, active slot and image digest. Keep two matching private full-flash backups and verify the recovery plan. Stop on any mismatch. Power loss during an update can prevent boot. See [Espressif’s flash tool reference](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html).

## What was checked

Host tests compared state and round frames with the themed v0.12.24 reference. Simulated driver tests cannot confirm screen appearance, speaker quality or button feel. See [Validation](Validation.md) for counts, hardware results and open checks.
