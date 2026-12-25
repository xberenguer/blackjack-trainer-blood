# Blackjack Trainer in Blood

**[v1.0.2](CHANGELOG.md) · M5Stack StickS3 · [Written in Blood](docs/Implementation.md)**

Play blackjack with two buttons. Test a decision, switch on coaching, or work through the count one card at a time. The trainer uses virtual chips and runs offline.

This is a standalone [Blood](https://github.com/anomalyco/blood) port of [xberenguer’s Blackjack Trainer](https://github.com/xberenguer/blackjack-trainer/tree/v0.12.24). The first target is **M5Stack StickS3**. The rules, action values, training, menus and 240 × 135 drawing code live in [src](src). The device runs that code natively. C handles hardware, input timing and the runtime. Xtensa assembly starts the device. The original game runs separately for comparison. This repository includes the validation reports and omits the private comparison code. [See what runs on the Stick](docs/Implementation.md).

[Build](docs/Toolchain.md) · [Install or restore](docs/Install.md) · [Validation](docs/Validation.md) · [Coverage](docs/Coverage.md) · [Credits](NOTICE.md)

## Play

| At the table | Grey | Blue |
| --- | --- | --- |
| Opening cut | Move the cut | Accept |
| Player turn | Hit | Stand |
| Insurance | Change the choice | Confirm |
| Finished hand | Review split hands or adjust the bet | Continue |
| Menu | Next item | Select |

Hold **Grey** for the menu. Legal double, split and surrender actions appear at the top. Hold **Blue** at the table to switch modes. Holds take 0.85 seconds. At the first cut, hold Blue for 1, 6 or 8 decks. Holding Grey there jumps to 100% volume, then 10% on the next hold. Use Settings → Sound for finer control. Press both buttons to submit a count answer.

| Mode | What happens |
| --- | --- |
| Off | Play without grading your hand decisions. |
| Test | Make your decisions, then review them after the hand. |
| Coach | Pause on a mistake. Keep the first grade whether you follow the advice or play your choice. |
| Guide | See live advice and counts. Guided decisions are marked assisted. |

Choose Basic or Hi-Lo, practice counts, bets and deviations, or inspect strategy charts and expected values. Change the rules, limits, speed and seats. Review the session graph, decisions and bankroll over time.

The menus use a dark red theme. “Blue” in the help text refers to the button on the StickS3. A restart starts a fresh six-deck session with $1,000 in chips and a $5 bet. The game starts with red felt and red card backs 75% of the time. [Details and measured limits](docs/Coverage.md) include the exact odds, numerical bounds and simulation timing.

## Build and try it

Use the [pinned toolchain and import steps](docs/Toolchain.md) with a separately supplied, authorized v0.12.24 archive. The project keeps the original asset banks private. After setup, run these commands from the repository root.

```bash
bash build.sh
python3 -B tools/check_link.py
python3 -B tools/preview.py "$BUILD"
blood --db "$BUILD/db" test --release
python3 -B test/board/run.py
"$BLOOD_ESP_TOOLS/env/bin/python" -B test/install.py
```

Open `Play Blood.html` in the private build folder. Use the on-screen buttons, ← and →, or G and B. This preview runs the same Blood game through WebAssembly. Its session resets on reload.

The StickS3 image is **app-only**. The [paired installer](docs/Install.md) accepts an exact stock v0.12.24 installation. It checks the layout, protects unrelated flash and verifies the backup before programming. Never use the image as a full-chip bundle.

The round Waveshare 1.75C remains a future target. For the original devices and browser edition, see the [upstream project](https://github.com/xberenguer/blackjack-trainer).

## Project status

The main menu shows `v1.0.2`. The device image identifies itself as `1.0.2-blood`. The red build passed a full flash readback. Its post-restart screen checks are pending. The [test report](docs/Validation.md) covers 35,465 host checkpoints, comparisons with the original version text and the limits of the hardware tests. The [engine report](docs/Engine.md) covers 17,780 simulated rounds. Read [the notices](NOTICE.md) for attribution and the scope of this source release.
