# Release notes

## v1.0.3 · Waveshare 1.75C, browser play and device installation

- Added the [round Blood build](docs/Waveshare.md) and a side-by-side player guide for both devices. The gallery uses synthetic hands and red felt with red backs.
- Count assistance now follows what appeared during a deal, including switches out of Guide, exposed-card checkpoints and settlement.
- Added regression tests for assistance, round display and sound drivers, and a second firmware link audit.
- Added an online Blood player with verified game files and an offline build option.
- Added a separate Blackjack Trainer in Blood entry in the web flasher. StickS3 has app and first-install images. Waveshare requires the factory layout and receives only an application update.
- Added automated builds, [firmware packaging](docs/Releasing.md) and publication checks. Both menus now identify version 1.0.3. The [build lock](release.lock.json) pins the images.
- The browser installation paths are in preview. Automated checks use simulated flash. Previous physical board results apply to the earlier images identified in the validation report.

## v1.0.2 · Red menus, study progress and playback

- The six shared menu colors now use the original RGB values with red and blue swapped. The cards, startup probabilities, chart keys and button labels stay the same.
- True counts shown to one decimal place now use the same rounding as the original game. For example, a running count of −19 with 80 undealt cards displays −12.3.

- Custom studies now keep samples at every checkpoint in the StickS3’s external RAM. The graph and report use the same group of finished sessions while the next result is being prepared. A fallback is available when the memory check fails.
- Study controls now preserve the correct selection after a replacement prompt. Opening a lesson suspends the simulation until you return.
- The speaker driver refills its eight audio pages while drawing. Brightness follows the original conversion at all 256 input levels.
- The menu shows `v1.0.2` and the device application reports `1.0.2-blood`. The [validation report](docs/Validation.md) separates hardware results from host comparisons.

## v1.0.1 · Decision review and split controls

- EV Review now keeps full precision until it displays the value and cost of a decision. This corrects rounding differences of a cent on some wagers.
- Holding Blue on Seat Cards now shows the training mode for one second. The final two Rules pages keep their page controls visible.
- Releasing a button during a split reveal no longer acts on the next hand when the release and the transition occur in the same poll. The offline preview follows the same timing.
- After a successful recovery from an audio buffer underrun, playback continues with the unread samples. A failed recovery leaves the output silent.

The menu shows `v1.0.1`. The application reports `1.0.1-blood`. The original art, sound bank, rules and starting color probabilities are unchanged from v1.0.0. See the [validation results](docs/Validation.md) for the checks and remaining limits.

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
