# Credits and redistribution

Blackjack Trainer in Blood adapts the M5Stack StickS3 and Waveshare 1.75C editions of [Blackjack Trainer by xberenguer](https://github.com/xberenguer/blackjack-trainer/tree/v0.12.24). Credit for the original game, interface, training material and study design belongs to that project. This is an independent port. The original project does not distribute this build.

## Source baseline

| Input | Pin |
| --- | --- |
| Release | [0.12.24](https://github.com/xberenguer/blackjack-trainer/releases/tag/v0.12.24) |
| Revision | `60b75ea58fa9351d547349acd54545d49a634e3b` |
| Authorized source ZIP, SHA-256 | `afba972209622653ee1907ac7cebf7f3be97b97958f67962797ce3585d983114` |
| Stock StickS3 app, SHA-256 | `c145e3d12a5a49bfdc915745d611f1fbb0a141d477ee78e3d39584b8c4e74e0c` |

The game was written in [Blood](https://github.com/anomalyco/blood) against the supplied release. It retains the original terminology, rules, chart content, illustrations and sound selections in the private build. The [build guide](docs/Toolchain.md) lists toolchain versions. The firmware startup includes the Cadence and Espressif notice in [boot.S](device/boot.S). Board support draws on the supplied StickS3 and 1.75C hardware configuration and Espressif's ESP32-S3 register definitions. The original compiler inputs, reference programs and comparison scripts remain outside this repository. The [validation report](docs/Validation.md) describes their role.

## Scope of this source package

Credit for the original work remains with the authors identified by the upstream project. This release makes no blanket license grant. The upstream Cargo metadata declares MIT. Its [publication audit](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/PUBLISHING.md) calls for clarification of license scope. The predecessor Video Poker program has a separate GPL-2.0-or-later notice. Review authorization for adapted code, in-game text and documentation before public distribution.

The [third-party notes](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/THIRD_PARTY.md) and [asset source index](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/asset-source-index.json) explain the provenance of the cards and buttons, Venetian chip photographs, Stardust marks, Arial glyphs and Ultimate X clips. No third-party redistribution grant is implied. Review the applicable toolchain and runtime notices separately before distributing a binary.

The source tree contains no raw asset banks, supplied archive, full reference implementation, flash dumps, embedded browser bundle or firmware binaries. Use [the importer](tools/source.py) and [bank verifier](device/verify.py) locally with an authorized copy. The illustrated guide adapts the original README. Its 157 synthetic screenshots and animations were rendered from Blood with the approved color changes. Two navigation images complete the gallery. Visible artwork and marks require rights review before publication. Keep device captures and offline previews private. The separate [firmware releases](https://github.com/xberenguer/blackjack-trainer-blood/releases) contain embedded graphics, text and audio. Each published package includes FIRMWARE-NOTICES.txt. The [web player](https://xberenguer.github.io/blackjack-trainer-blood/) loads and verifies assets directly from the original project. It includes runtime notices. Backups and board identities never belong in an issue, commit, release or public log.
