# Blood v1.0.0 validation against Blackjack Trainer v0.12.24

The installed **Blood v1.0.0** build passed 355 of 355 sampled screen and state checks on one M5Stack StickS3. A second full read after testing matched the verified 8 MiB flash image. The board then started a fresh session on red at 20% volume.

The reference was xberenguer’s StickS3 edition, revision `60b75ea58fa9351d547349acd54545d49a634e3b`. A separate native process ran the Rust controller for comparisons. The reference harness, comparison scripts, board automation and raw captures are private. This report summarizes the evidence and identifies the tests included in the public source. See [coverage and differences](Coverage.md) for the limits of the comparisons.

## Reference and build

- The archive importer verified the exact ZIP digest, revision comment and all 1,641 extracted files. The [notice](../NOTICE.md) identifies the source and device release.
- The stock release offers distinct first-install and app-only paths. This project targets the matching 8 MiB stock layout and app0 at `0x10000`. The build never generates a replacement loader.
- The 0.12.24 release change covers the Guide split reveal. The regression traces exercise the two-second display interval at both speeds. The released StickS3 starts fresh after restart. Browser profile storage and launcher preferences are outside the device target.
- The engineering checks used ARM64 Linux with Blood 0.0.22 build 8172ba85. [Toolchain.md](Toolchain.md) specifies the compiler, target tools, offline dependencies and import steps.

## Independent version comparison

The main menu in [lists.blood](../src/lists.blood) shows `v1.0.0`. The [ESP application descriptor](../device/boot.S) reads `1.0.0-blood`. The supplied release stays pinned at `v0.12.24`. The [implementation audit](Implementation.md) follows the Blood functions from source to the linked firmware.

For ordinary frame comparisons the private harness changed one expression in a temporary copy of the reference renderer so the expected main menu displayed `v1.0.0`. The harness checked the source digest and required a single occurrence of the original expression. All 32,400 pixels remained in the comparison. The original archive and extracted source stayed intact.

A separate check reran all 303 menu routes against the **unmodified** renderer. All 4,823 shared states matched. Of those frames, 3,398 were identical and 1,425 displayed the two different release labels. The test verified the digest of each version’s 41 × 7 pixel text rectangle and compared every remaining byte. The opening menu had 199 changed pixels, all within x = 191–231 and y = 6–12. These routes are also in the table below.

## Controller comparison

Every matched event includes the shared controller fields, a full 240 × 135 RGB565 screen, the number of cues and the ordered clip IDs. An event may be a button or an explicit wait. Counts include repeats. The test does not observe every instant between events.

| Test group | Matched / tested |
| --- | ---: |
| Menu navigation and settings | 4,823 / 4,823 |
| Count and wager practice | 2,812 / 2,812 |
| Deviation practice and reports | 401 / 401 |
| Short regression cases | 168 / 168 |
| Study setup and completed results | 2,568 / 2,568 |
| Solo, 129 seeds × 10 rounds | 9,362 / 9,362 |
| Two other seats, 30 seeds × 6 rounds | 2,536 / 2,536 |
| Six other seats, 30 seeds × 6 rounds | 3,727 / 3,727 |
| Advice and review paths | 8,816 / 8,816 |
| **Controller total** | **35,213 / 35,213** |

Two additional host runs on the preceding private build covered longer games. The twelve 100-round solo traces matched 8,213 of 8,213 checkpoints. Twelve 40-round traces with all seven seats matched 8,205 of 8,205. These counts are separate from the table.

The controller tests reached 88 of the 94 named views. Six remained unobserved in these runs. They were BasicReference, DualBoot, HelpMenu, Leave, Session and Summary. The standard StickS3 build routes users through the full chart, direct help topics and current session menus. Some older handlers remain in the upstream source. Dual boot requires a separate build option.

A separate study test checked 981 graph and detail frames after stopping, updating and resuming a 128-session simulation. Groups were matched by completed sessions. The current progress during computation can differ because the port recalculates parts of the graph to conserve memory.

## Included tests and private checks

The public source includes the Blood tests in [src](../src), the [board logic tests](../test/board/README.md) and the [installer tests](../test/install.py). The remaining results come from private host and device comparisons. The [build guide](Toolchain.md) covers the public toolchain.

| Layer | Evidence |
| --- | --- |
| Blood | 17 unit tests including time rollover, restart behavior and all 6,000 palette buckets. No lint findings. |
| Engine | 142,793 snapshots over 17,780 rounds, including 54 emergency shuffles and 1,401 insurance offers. [Engine results and limits](Engine.md). |
| Expected value | 54,288 additional two-card situations. Computed values compare at millionths of the original wager. |
| Rendering | 2,516 graphics checks plus 8,194 rounding inputs. |
| Sound | Exact digest for all 841,872 bytes of the original sound bank. All 6,619,136 combinations of 16-bit input and whole-percent gain matched the original signed conversion in both the Stick driver compiled on the host and the offline preview. The test also verified both packed stereo channels. |
| Hardware model | [Board logic tests](../test/board/README.md) exercise control timing, split transitions and audio with synthetic buffers. No sound is played. |
| Installer | 12 synthetic tests using an in-memory device, including interrupted writes, pairing failure, readback and rollback. |
| Offline preview | Headless Chrome with audio muted, network disabled and separate desktop and phone viewports. Cut, deck selection, play, menu, count quiz, simultaneous submit, restart, keyboard and touch checked. |

Separate upstream checks recorded 459 passing core Rust tests. Two upstream checks need context. The historical table fixture disagrees with the supplied release on its older reference frames. The Chrome resume automation expects earlier menu positions and hold behavior. Neither is counted as an unqualified pass. Earlier checks of the original Rust targets included StickS3 versus Waveshare and native versus browser. Those do not establish a round-screen Blood port.

## Physical StickS3

### Installed v1.0.0 build

A clean build reproduced the [locked outputs](../release.lock.json), including the 3,162,128-byte application with SHA-256 `a7b70e0926c9e954ceb6916f8394d241bd4276212b19d1af0c2462f2f8954e1b`. The device changes from the preceding build were the visible version and application descriptor. The asset bank digest stayed the same.

The installation used one paired board. The first preflight lost USB contact before programming. Board identity, security settings, partition layout and the full flash digest passed on retry. A private deployment script wrote only the application at `0x10000`. The first 8,388,608-byte readback matched the planned image, preserving the bootloader, partition sector, OTA information and data partitions. Offline recovery tests reconstructed both the preceding Blood image and the original stock firmware.

| Check | Result |
| --- | --- |
| Main menu | All 64,800 framebuffer bytes collected over USB matched the v1.0.0 host build and the version-adjusted reference. |
| 20 scripted routes through 41 views | **355 / 355** captured screens and shared states matched the Blood WebAssembly build and the version-adjusted reference. |
| Replay against the unchanged stock renderer | 278 identical frames and 77 main menus differing only in the verified version text. |
| Guide split reveals | All eight frames matched. Intervals including display transfer and polling were 2,021 and 2,053 ms on Fast, and 2,025 and 2,053 ms on Normal. |
| Muted audio and display telemetry | The board completed 397 cues with no observed queue drops, underruns, stalled transfers, amplifier errors, I²C errors or display timeouts. |
| Final verification | A further read after the scripted routes matched all **8,388,608 bytes** of the verified image. A fresh boot succeeded with red felt and the default **20% volume**. |

The routes used logical USB button events and silent output. Captures show the real device framebuffer before it reaches the panel. The tests bypassed the switches and did not measure physical color, perceived timing or acoustic quality. The 100-round endurance run and human observations below belong to earlier builds.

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

The first implementation restarted the digital audio stream for each clip. Both the later development build and v1.0.0 keep the stream running between ordinary cues. The application uses 14 supplied clips at a nominal 22,050 Hz. The test mute disables the amplifier and substitutes zeroes at the output while still exercising the sample converter, queue and transfer timing.

The normal playback buffer holds eight pages of 256 frames. The port can queue three more pages before a long draw, adding up to about 35 ms. Bursts of USB commands can interrupt the Win and Blackjack cues at different times because the port reads one event at a time. If the audio buffer runs dry, the port drops the unfinished clip during recovery. The reference retains the unread part. No such underrun appeared in the final route run.

The checks support agreement for the recorded inputs. They do not establish universal 1:1 equivalence or verify the sound heard from the speaker on v1.0.0.
