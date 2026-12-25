# Release notes

## v1.0.0 · Blackjack Trainer in Blood

The first standalone StickS3 release of the Blood port follows [Blackjack Trainer v0.12.24 by xberenguer](https://github.com/xberenguer/blackjack-trainer/tree/v0.12.24). The port has its own release number. The main menu shows `v1.0.0` and the application descriptor reads `1.0.0-blood`.

- Play solo or with up to six additional seats. Review first decisions with Test, Coach or Guide.
- Practice Hi-Lo, bet sizing and deviations. Explore charts, hand values, session reports and long-run studies.
- Red felt with red backs appears on 75% of starts. The opening palette affects the artwork only.
- Run the same Blood game locally in a WebAssembly preview. The board and preview both start a fresh session after a restart.

The version update changes the label and firmware metadata. Gameplay and asset banks are unchanged from the preceding private Blood build. The trainer runs in Blood with C and assembly support on the StickS3. [Implementation](docs/Implementation.md) explains which tools compile the game. The comparison tests stay private. This source package includes their results and the standalone unit, board and installer tests.

### Installation and scope

This is a source release for M5Stack StickS3. Follow the [build guide](docs/Toolchain.md) with a separately authorized copy of the reference archive. The [installer](docs/Install.md) expects the exact stock StickS3 v0.12.24 layout. Images are app-only. This repository excludes media banks, compiled firmware, device backups and binaries. See [credits and redistribution](NOTICE.md).

The [validation report](docs/Validation.md) separates device checks from host comparisons. [Coverage](docs/Coverage.md) lists the remaining limits, including study progress timing, numerical boundaries and physical input checks. The round Waveshare target is planned.
