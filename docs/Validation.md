# Blood validation against Blackjack Trainer v0.12.24

## Version 1.0.3

The menu label and firmware descriptor changed for this release. Game logic is unchanged from the two-device revision at [f449122](https://github.com/xberenguer/blackjack-trainer-blood/commit/f449122f60ff1f21b1d00cc058dcc00863dcc729). The screenshot gallery and full gameplay comparisons below were produced before the version change.

| Target | Application size | SHA-256 |
| --- | ---: | --- |
| StickS3 | 3,174,608 | `384d5350f49372dd2315b55f8b51c887d2c497e60b1191fee04f339fc8e47058` |
| Waveshare 1.75C | 3,300,496 | `9248339692095e961a3cd225c008ca856606751e3dffdb73db066b8f21dfa9cf` |

Both builds passed their link and image checks. The host ran 21 Blood tests, both board simulations, the offline installer tests and nine packaging tests. The web flasher accepted the two release applications in simulated flash, detected an identical repeat and restored the original simulated bytes. These checks used no physical USB device. Browser installation remains in preview.

The browser player passed cut, deal, menu, restart and retry checks in Chrome at desktop and phone screen sizes. The [automation](Releasing.md) tests damaged inputs and checks deployed page and WebAssembly hashes.

## Earlier two-device comparison

The two layouts share the Blood engine. The host suite checked **142,793 engine snapshots**, including **17,780 rounds**, with separate screen comparisons for the [StickS3](#controller-comparison) and [Waveshare](#waveshare-175c). The tested StickS3 tag and two-device development revision both displayed 1.0.2. The hardware sections identify the images used.

The references were xberenguer’s StickS3 and Waveshare editions at revision `60b75ea58fa9351d547349acd54545d49a634e3b`. A separate native process ran the Rust controller for comparisons. The reference harness, comparison scripts, board automation and raw captures are private. This report summarizes the evidence and identifies the tests included in the public source. See [coverage and differences](Coverage.md) for the limits of the comparisons.

## Reference and build

- The archive importer verified the exact ZIP digest, revision comment and all 1,641 extracted files. The [notice](../NOTICE.md) identifies the source and device release.
- The stock release offers distinct first-install and app-only paths. The StickS3 installer targets the matching 8 MiB stock layout and app0 at `0x10000`. The build never generates a replacement loader.
- The 0.12.24 release change covers the Guide split reveal. The regression traces exercise the two-second display interval at both speeds. The released StickS3 starts fresh after restart. Browser profile storage and launcher preferences are outside the device target.
- The engineering checks used ARM64 Linux with Blood 0.0.22 build 8172ba85. [Toolchain.md](Toolchain.md) specifies the compiler, target tools, offline dependencies and import steps.

## Independent version comparison

The comparison build displayed `v1.0.2` and used the application descriptor `1.0.2-blood`. The supplied release stays pinned at `v0.12.24`. The [implementation audit](Implementation.md) follows the Blood functions from source to the linked firmware.

The private harness checks the source digests and builds a temporary reference with the port’s version text and the six shared menu colors below. Each RGB triplet swaps its red and blue values before conversion to the Stick’s RGB565 format. Anti-aliased text and fading list rows are drawn again with these colors. The tests compare all 32,400 pixels, including blended edges. The supplied archive and its extracted contents remain unchanged.

| Menu color | Original RGB | Blood RGB |
| --- | --- | --- |
| Background | 7, 5, 30 | 30, 5, 7 |
| Row | 24, 19, 59 | 59, 19, 24 |
| Selected row | 44, 38, 83 | 83, 38, 44 |
| Divider | 61, 49, 98 | 98, 49, 61 |
| Muted text | 168, 155, 193 | 193, 155, 168 |
| Footer | 11, 8, 36 | 36, 8, 11 |

A second reference build keeps the new palette but displays the original `v0.12.24` label. Across 303 menu routes, all 4,823 shared states matched. Of those frames, 3,398 were identical and 1,425 displayed the two different release labels. The test checked each label’s 41 × 7 pixel rectangle against a separate digest and compared every other byte. The opening menu had 200 changed pixels, all within x = 191–231 and y = 6–12. These routes overlap the table below.

A further test used the **untouched stock renderer** and a separate navy comparison build. It compared six versions across all 303 routes, including both Blood builds and native reference renders with each palette and version label. For each version of the menu colors, both Blood and native output matched at all 4,823 events, including shared state and cues. Holding the label fixed across the two palettes, 27,635,620 pixels stayed the same, 114,258,162 changed by direct color substitution and 14,371,418 changed through blending. The blend checks include faded rows and translucent card edges. All 156,265,200 pixels were accounted for.

## Controller comparison

Every matched event includes the shared controller fields, a full 240 × 135 RGB565 screen, the number of cues and the ordered clip IDs. An event may be a button or an explicit wait. Counts include repeats. The test does not observe every instant between events.

| Test group | Matched / tested |
| --- | ---: |
| Menu navigation and settings | 4,823 / 4,823 |
| Count and wager practice | 2,812 / 2,812 |
| Deviation practice and reports | 401 / 401 |
| Short regression cases | 420 / 420 |
| Study setup and completed results | 2,568 / 2,568 |
| Solo, 129 seeds × 10 rounds | 9,362 / 9,362 |
| Two other seats, 30 seeds × 6 rounds | 2,536 / 2,536 |
| Six other seats, 30 seeds × 6 rounds | 3,727 / 3,727 |
| Advice and review paths | 8,816 / 8,816 |
| **Controller total** | **35,465 / 35,465** |

A separate set of 34 EV Review routes matched **865 of 865** frames, shared fields and ordered sound cues. The tests covered seven choices across Basic and Hi-Lo, bets of $5, $100 and $130, split funding and review history. Before the fix, 20 frames differed. A $100 hand with a hard 12 against 4 showed −$20.59 in review. Retaining the unrounded estimate restored the original −$20.58. The 865 comparisons overlap the table and are counted separately.

A separate 146-event bankroll trace matched every checkpoint. Starting with $1,000, the test used all three deposit sizes to reach $10,000,000, tried another $1,000 and checked that the rejection left the displayed balance unchanged.

Two additional host runs on this release covered longer games. The twelve 100-round solo traces matched 8,287 of 8,287 checkpoints. Twelve 40-round traces with all seven seats matched 8,105 of 8,105. These counts are separate from the table.

An additional stress test ran every combination of the four training modes and seven table sizes for 150 rounds each. All 50,192 sampled events matched across 4,200 rounds. A prior run found a difference of one tenth in the displayed true count during another player’s turn. With a running count of −19 and 80 cards left, the original showed −12.3 and the port showed −12.4. The display now uses the same floating-point deck fraction as the reference. All 133,536 signed test cases matched across counts from −160 through +160 and 1 through 416 remaining cards. This change affects the one-decimal display only.

The controller tests reached **88 of 94** view names. A review of the supplied [menu definitions](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/src/menu_ui.rs) and [StickS3 configuration](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/firmware/Cargo.toml) found no normal button path to the six remaining views from a fresh stock game. This is source evidence only.

| Unobserved view | How the stock StickS3 behaves |
| --- | --- |
| BasicReference, HelpMenu | The visible chart opens FullStrategyChart. Controls and training topics have direct links. Older selections are retained for checkpoints. |
| Session, Leave, Summary | The visible Session entry opens SessionMenu with overview, reports, bankroll and new session. The older end-session flow leads to Leave and Summary. |
| DualBoot | The stock build omits the optional launcher preference feature. |

The study comparisons used a clock that advances by 10 ms with up to 64 work units per tick. In 46 timed routes, **2,932 of 2,932** checks matched, including graph updates, switching to a lesson and replacing a running study. Across nine additional stop, update and resume routes, **1,443 of 1,443** checks matched at the same simulated times. These are separate from the controller total. Real processing speed depends on the board, drawing and audio work.

A separate low-memory run limited the study buffer to one word. It repeated all 65 study routes with 2,568 matching events. For another 981 graph and report frames, the tests compared results after the same number of completed sessions. Those comparisons use different elapsed times because the fallback recalculates some results.

## Included tests and private checks

The public source includes the Blood tests in [src](../src), the [board logic tests](../test/board/README.md) and the [installer tests](../test/install.py). The remaining results come from private host and device comparisons. The [build guide](Toolchain.md) covers the public toolchain.

| Layer | Evidence |
| --- | --- |
| Blood | 21 unit tests per target including time rollover, restart behavior and all 6,000 palette buckets. No lint findings. |
| Engine | 142,793 snapshots over 17,780 rounds, including 54 emergency shuffles and 1,401 insurance offers. [Engine results and limits](Engine.md). |
| Expected value | 54,288 additional two-card situations. Computed values compare at millionths of the original wager. |
| Rendering | 2,516 graphics checks plus 8,194 rounding inputs. A separate 340-event comparison matched all 17 start palettes from the cut screen through settlement. |
| Sound | Exact digest for all 841,872 bytes of the original sound bank. All 6,619,136 combinations of 16-bit input and whole-percent gain matched the original signed conversion in both the Stick driver compiled on the host and the offline preview. The test also verified both packed stereo channels. |
| Hardware model | [Board logic tests](../test/board/README.md) exercise control timing, 12 split transitions, eight cases where button sampling coincides with a transition, audio with synthetic buffers, all 256 brightness settings and 19 simulated external RAM scenarios. Both standard and sanitized runs passed. No sound is played. |
| Installer | 14 synthetic tests using an in-memory device, including interrupted writes, pairing failure, readback and rollback. |
| Offline preview | Headless Chrome with audio muted, network disabled and separate desktop and phone viewports. Cut, deck selection, play, menu, count quiz, simultaneous submit, restart, keyboard and touch checked. A separate simulated clock checks press, hold and release at the 900 ms split boundary and exercises pausing, resuming and restarting a custom study. |

Separate upstream checks recorded 459 passing core Rust tests. Two upstream checks need context. The historical table fixture disagrees with the supplied release on its older reference frames. The Chrome resume automation expects earlier menu positions and hold behavior. Neither is counted as an unqualified pass. Earlier checks of the original Rust targets included StickS3 versus Waveshare and native versus browser. The round Blood build has its own checks below.

## Waveshare 1.75C

The 466 × 466 reference uses the original round display code, the Blood version label and the same red menu colors. Each full frame comparison checks 217,156 RGB565 pixels. The [round driver tests](../waveshare/test/run.py) exercised 12 simulated peripheral cases and a platform test in both standard and sanitized builds. These covered two orientations, queued buttons, audio mute, timeouts, frame stability and external memory boundaries.

For the [locked Waveshare build](../release.lock.json), **70,213 of 70,213** samples matched across 1,691 route executions. The comparison checks the fields both sides expose, ordered sound requests and complete round frames. The 61,451 baseline samples include 3,330 settled rounds in game scenarios. The other 8,762 samples come from 227 targeted assistance routes and 24 mixed-timing traces. The tests use simulated waits. They count repeated frames and overlapping routes.

The baseline sampled **88 of 94** view identifiers. Its unsampled identifiers are `BasicReference`, `DualBoot`, `HelpMenu`, `Leave`, `Session` and `Summary`. The earlier direct chart harness separately checked 7,075 forced screens, including legacy references, and 233 chart events. A forced display does not establish a reachable menu entry.

Changing modes during a deal exposed a grading bug in the port. An early visible count could be forgotten when the user left Guide before the last card appeared. The fix tracks hand assistance separately from count-quiz assistance. A quiz concerns the current exposed cards. The 8,762 extra checks also passed on the compact build and are separate from its 35,465 main checks.

The gallery uses synthetic hands. All 93 source frames for the round images matched the themed reference. The compact gallery used 104 captures and six additional prepared states. The finished page uses 80 compact images, 77 round ones and two navigation buttons in the original 163 positions. Image dimensions, placement order, GIF frame counts, delays and loops match the supplied guide. All four animations use six encoded frames. Repeated placements and GIF frames contribute to these different counts.

### Physical Waveshare

The tested board was an ESP32-S3-Touch-AMOLED-1.75C with 8 MiB of PSRAM, a 32 MiB flash and an existing multiboot layout. Two independent full reads matched. A private installer checked the paired USB and chip identity, security configuration, memory, loader, partition checksum and selected application before either write. It changed the Blackjack slot only. The launcher, other applications and separate storage were preserved.

The [recorded build](../release.lock.json) is a 3,300,496-byte app. Device checksums matched the planned 32 MiB flash contents. The full 5,701,632-byte slot matched byte for byte, including all 2,401,136 bytes of erased padding. An offline rollback reconstructed the earlier verified Blood image exactly.

Every listed input was sent as a logical button event over USB. The board ran native Blood code and returned its status and selected 466 × 466 frames. Each sampled state was compared with both the host Blood implementation and the pinned original with adjusted menu colors and version. Captured frames had to match both references byte for byte. The amplifier was held off and output samples muted during scripted play.

The final board run matched **751 sampled states and 169 complete display buffers across 45 views**. This total counts the following groups once each. The two opening routes account for 27 states and 15 captures. It excludes independent timing probes, the initial firmware candidate, extra diagnostic replays and the fresh boot check.

- **Opening and colors** — The earlier cut screen took 529 ms to draw on the board. Reusing overlapping card pixels reduced it to 263 ms on a subsequent boot. These are single observations. The display transfer took another 50 ms. The board reached red felt and red backs through Settings and dealt the exact 2♥ and Q♦ against 5♥ in the README. The 217,156-pixel buffer matched the Blood gallery source. All 170,580 visible pixels and the surround also matched the 530 × 530 PNG.
- **Guide split** — Eight captured frames matched at Fast and Normal. At both speeds the observed intervals were 2,233 ms and 2,243 ms. Subtracting the following redraw and panel transfer leaves a 2,000 ms hold in each case.
- **Bankroll study** — The PSRAM scheduler finished and published 128 sessions configured for 100 rounds each. All 66 sampled states and 20 sampled screens matched. This included the graph, six report pages, wrap to the first page and a return to the burn screen.
- **Controls and menus** — All 430 logical events from 24 scripted routes matched across 44 views. These routes include 99 full-screen captures. They cover four training modes, insurance, split play, decision review, strategy charts, count and wager practice, deviation drills, settings, session reports, seat selection and refill at zero balance.
- **Assistance regression** — In eight steps with two complete captures, the board changed from Guide through Off into Test during the deal. The final review correctly counted one assisted decision and zero independent correct answers.
- **Endurance** — In 100 consecutive rounds the game reached shoe two after round 46 and shoe three after round 92. The final balance was $870 from a $1,000 start. All 212 states and 25 selected screens matched.

The recorded states reported zero input queue overflows, SPI faults, display timeouts, I²C errors, audio underruns or dropped sound requests. The device took 64–279 ms to draw the sampled frames and 49–59 ms to transfer them. The hardware checks exercise firmware logic, the panel transfer and the muted audio path. They do not verify the physical switches, visible contrast, screen orientation as held, perceived speed, speaker volume or sound quality.

Two early captures sampled a different animation phase. The first showed the 40 ms deal state while the reference had advanced to 180 ms. Both frames were independently reproduced. The second captured a temporary Guide label before it disappeared. The observed frame matched the earlier Guide state. We repeated the route after allowing the display to complete the redraw. Settled screens and scores agreed. Rendering time and the roughly 1.26-second USB transfer per complete frame affect sampling. The checks do not establish identical wall-clock pacing.

After the run, the installer compared device checksums against the full 32 MiB plan again. The board restarted with zero inputs, a fresh $1,000 balance, a $5 bet, six decks, 20% volume and the test mute cleared. The live opening frame matched one of 17 legal cut positions generated by both host versions. No sound had played at the time of the startup check.

## Physical StickS3

The new [two-device revision](../release.lock.json) adds an assistance fix after the last StickS3 flash. Its compact firmware has passed host and link checks. It has not yet been installed on the StickS3.

### Installed v1.0.2 tag

The tagged red StickS3 build (SHA-256 `af4be06e6e5573f6c47cc9492807d3425ce5b53cfc249d2acdd151a8a56cd4c1`) produced a 3,172,944-byte application. A separate clean build reproduced the firmware, ELF, bank and offline preview byte for byte. Before installation, we verified the paired board, security settings, flash digest and partition table. The private updater changed only application sectors from `0x10000` through `0x316fff`. The full 8 MiB readback matched the planned image exactly, including the original loader, partition table and data. The preceding Blood build and the stock image both reconstructed correctly offline.

The updater confirmed the device write digest and compared all 8,388,608 flash bytes before requesting a restart. USB did not reconnect after the reset. Boot, panel output, controls, playback and live gameplay on this red build remain unverified. The hardware results below belong to earlier firmware.

### Earlier v1.0.2 candidate with navy menus

The previous candidate had the same menu label but used the navy colors and the earlier one-decimal true-count formatter. Its application SHA-256 was `3c2fb5536c757e03ed09b4f7a21f42ae361bb074c09acba937cf2e80a0d9075d`. On the paired StickS3 it passed 430 screen and state checks across 44 views, all eight Guide split screens, and a separate 128-session study with 78 state checks and 25 screen captures. A 100-round run across three shoes matched all 224 states and 113 sampled screens. A second read matched all 8,388,608 flash bytes. The hardware tests were muted.

### Previous v1.0.1 build

A clean build reproduced the v1.0.1 outputs, including the 3,161,232-byte application with SHA-256 `82337ce44819190af8e9156b2d9120883738e1f4fd6e3bab81e16cf71e224a6a`. The [patch notes](../CHANGELOG.md) cover the changes since v1.0.0. The asset bank digest stayed the same.

The installation used one paired board. Board identity, security settings, partition layout and the full flash digest were checked before programming. A private deployment script wrote only the application at `0x10000`. The initial 8,388,608-byte readback matched the planned image, preserving the bootloader, partition sector, OTA information and data partitions. Offline recovery tests reconstructed both the preceding Blood image and the original stock firmware.

| Check | Result |
| --- | --- |
| Main menu | All 64,800 framebuffer bytes collected over USB matched the v1.0.1 host build and the version-adjusted reference. |
| 24 scripted routes through 44 views | **430 / 430** captured screens and shared states matched the Blood WebAssembly build and the version-adjusted reference. |
| Replay against the unchanged stock renderer | 333 identical frames and 97 main menus differing only in the verified version text. |
| Guide split reveals | All eight frames matched. Intervals including display transfer and polling were 2,021 and 2,053 ms on Fast, and 2,024 and 2,053 ms on Normal. |
| Muted audio and display telemetry | The board completed 397 cues in the standard routes and 82 in the patch routes with no observed queue drops, underruns, stalled transfers, amplifier errors, I²C errors or display timeouts. |
| Endurance | 100 consecutive rounds across three shoes. All 224 sampled states and 113 captured screens matched. The amplifier stayed off for all 224 checks. |
| Final verification | A further read after the scripted routes matched all **8,388,608 bytes** of the verified image. A fresh boot succeeded with red felt and the default **20% volume**. |

The 430 checks include 355 standard events and 75 events for EV Review, Seat Cards and Rules. On the first patch run, two wager screens had already lost the one-second mode message by the time USB finished capturing the earlier frames. Those screens matched the original after the timeout. A 1.2-second wait after choosing the mode made the comparison repeatable. Host checks separately exercise the footer at 990 and 1,000 ms.

After the final readback, the opening screen matched one of the 17 legal cut positions in both host implementations. The board reported zero inputs and zero samples played, with the temporary test mute cleared.

The routes used logical USB button events and silent output. Captures show the real device framebuffer before it reaches the panel. The tests bypassed the switches and did not measure physical color, perceived timing or acoustic quality. The human observations below belong to an earlier build.

### Earlier development checks

Before the first write, two full reads of the original board matched. The private rollback retained enough information to reconstruct the stock image. The [installation guide](Install.md) describes the narrower scope of the public installer. Its install and restore tests used synthetic flash. Its verification command also ran on the paired board.

An early build completed 100 rounds across three shoes. All 224 sampled game states and 113 screens matched the original host controller. The endurance test switched sound off after the first 12 cues. The board reported 24,832 processed samples and zero underruns. An audible route test matched another 146 checks before it was stopped after a listener reported unusual sound during rapid playback.

The subsequent continuous-playback build still showed the upstream version number. Its application SHA-256 was `4a2f951e7f2eb3b8bd7dbe41f4ff00d4a880fa4a1093dddb049ddd5bcfc38b9a`. A complete readback matched the stock image outside the application. Restoring the replaced sectors in an offline copy reconstructed the original byte for byte.

| Earlier continuous-playback test | Result |
| --- | --- |
| 20 scripted routes | All 355 screens and shared states matched both hosts across play, seating, coaching, exercises, settings, reports, charts and refill. |
| Guide split reveals | All eight frames matched. Intervals were 2,022 and 2,053 ms on Fast and 2,025 and 2,053 ms on Normal. |
| 100 consecutive rounds | Across three shoes, all 224 sampled states and 113 complete screens matched the original controller. The separate hardware mute stayed on at every sample. Game sound was turned off after the first 12 cues. |
| Muted sound path | All 355 route samples showed a disabled amplifier. The board completed 397 cues and processed 1,043,328 samples with no observed queue drops, stalled transfers, underruns, amplifier errors, display timeouts or I²C errors. |

A second full read after the endurance test matched all 8,388,608 bytes of the earlier verified image. The board restarted on red felt with red backs, six decks, $1,000, a $5 bet, training Off, sound at 20% and zero input events. Its opening frame matched one of 17 legal cut positions on both hosts. USB status showed the test mute cleared, amplifier on, no pending clips and zero samples played. The tester later reported sharp text, good colors and card detail, a stable complete image, satisfactory audio and normal perceived timing. This was a subjective check of the earlier build.

### Speaker behavior and remaining limits

The first implementation restarted the digital audio stream for each clip. Recent builds keep the stream running between ordinary cues. The application uses 14 supplied clips at a nominal 22,050 Hz. The test mute disables the amplifier and substitutes zeroes at the output while still exercising the sample converter, queue and transfer timing.

The Stick driver now keeps eight 256-frame pages in flight and replenishes them at image and text drawing calls. Host checks exercised a synthetic 104 ms draw, 56 clip transitions, stalled transfers, DMA faults and restart failure. If recovery succeeds, playback continues with the unread samples. A failed restart shuts down output. No underrun was induced on hardware. Rapid USB inputs can still interrupt cues at different instants from the original.

The checks support agreement for the recorded inputs. They do not establish universal 1:1 equivalence or verify the sound heard from the speaker on v1.0.2.
