# Blood v1.0.2 coverage against Blackjack Trainer 0.12.24

The comparison targets are the M5Stack StickS3 and Waveshare 1.75C editions of xberenguer/blackjack-trainer, revision `60b75ea58fa9351d547349acd54545d49a634e3b`. The [importer](../tools/source.py) checks the archive digest and revision. The package implements the game, interface, graphics, exercises, analysis and study runner in Blood. The StickS3 build also uses C and assembly for board support and a small runtime. The Rust reference ran in a separate host process. The comparison harness and its scripts are private. This release includes the results and the [Blood source and unit tests](../src).

This report covers deterministic host comparisons. See the [validation report](Validation.md) for other checks and their scope. Agreement on the sampled routes leaves other inputs and timings unverified.

## Round layout

The [Waveshare results](Validation.md#waveshare-175c) cover the 466 × 466 display. The two layouts share the game, training, grading and analysis. The round renderer has its own page lengths, button legends, display choices and treatment of screen edges. The tables below describe the compact screen.

## Teaching modes

The StickS3 host run logged **35,465 matching checkpoints across 88 of 94 view identifiers**. Each checkpoint compared the shared controller fields, ordered sound requests and the full 240 × 135 RGB565 frame. The counts below include menus and waits, grouped by the teaching mode selected at the time. The 46 timed study routes and 34 EV Review routes were counted separately.

| Mode | Matching checkpoints | Behavior exercised |
| --- | ---: | --- |
| Off | 16,508 | Dealing, play and settlement leave hand training scores alone. Optional exercises keep their own scores. |
| Test | 6,559 | First legal answers and review after settlement. Hands without a decision can end without review. |
| Coach | 7,309 | Mistakes pause play. Keeping or changing a choice preserves the original grade. A regression exits the check, changes mode and acts again on the same decision. |
| Guide | 5,089 | Live advice, dealer rules, counts and assisted grades. Split tests cover the two-second reveal at both speeds. |

The log has no checkpoints for `BasicReference`, `DualBoot`, `HelpMenu`, `Leave`, `Session` or `Summary`. A view identifier alone does not establish whether a screen is reachable on the StickS3.

Basic and Hi-Lo are selectable separately from the teaching mode. One-deck play uses Basic decisions. The Hi-Lo policy uses exposed faces and the undealt card count, truncates the true count toward zero, and retains the running-count exceptions. It applies the insurance index only when insurance is affordable. The policy is a set of named indices, with no claim of exact remaining-shoe optimization.

## Other tested features

| Area | Evidence | Boundary |
| --- | --- | --- |
| Table, rules and money | The [engine comparison](Engine.md) recorded 142,793 matching command snapshots and 17,780 complete rounds. It covers single and multi-deck shoes, all seats, naturals, insurance, doubling, surrender, splits to four hands, funding and recovery. | Six engine profiles include a legacy profile. The visible preset picker offers five. Artificial shoe arrangements triggered the 54 discard recoveries. Five shoe arrays were compared element by element. |
| Menus and preferences | The menu sweep matched 4,823 events across 303 traces covering setup, seats, controls, brightness, rotation, sound categories, auditions, colors and speed. | Selected routes compare the logical settings and requested sounds. Physical switches, light levels and speaker output require separate checks. |
| Count and wager practice | The practice sweep matched 2,812 events across 112 traces. It covers running count, remaining decks, true count, repeat attempts, aid, predeal prompts, the editable example ramp and manual bets. | Assisted answers are separate. Example bets describe the configured ramp. The suite samples checkpoint histories and thresholds. |
| Deviation drills and session reports | Nine traces matched 401 events across target selection, help, replay, history, accuracy pages and reports before and after play. | Drill contexts are synthetic. Session summaries describe settled play. Their normal reference bands do not predict future profit. |
| Action values and review | The engine suite checks 54,288 two-card contexts. All 865 events across 34 EV Review traces matched, including insurance, split funding and cent rounding. | The supplied model assumes infinite-deck replacement after the peek. Split analysis requires a fully funded initial split. Hi-Lo and incomplete estimates are excluded from fixed-odds cost comparisons. The engine comparison rounds values to millionths of a wager. EV Review retains the chosen value and loss in double precision until display. |
| Graphics, cards and reference material | The graphics tests matched 2,516 drawing and measurement cases. They include card faces and backs, text, clipping, list controls, 150 strategy views including zoom, 15 count pages and profile-dependent guides. | Pixel agreement is measured in memory. It cannot establish color accuracy or legibility on an actual panel. |
| Expected results | The 65 setup and report traces matched 2,568 events. They cover recorded plans, the six-part risk lesson, scales, clipping, custom runs, uncertainty and zoomed replay. | Tests use the full study workspace. The fallback can show different intermediate results. |
| Study timing | All 2,932 events across 46 timed traces matched, including pause, update, cancellation, leaving and returning, replacing a run and lesson suspension. Nine more traces matched all 1,443 events through stop, publish and resume. | Both controllers received the same button events and simulated waits. Each partial-run trace checked all 101 graph points and the results pages. Actual elapsed time depends on the host. |

Additional regression traces matched 420 checkpoints, including refill after a full-bankroll loss, Coach exits, split reveals, opening shortcuts and the one-second training footer on Seat Cards and all seven Rules pages. Test counts include repeated pages and overlapping routes. They should not be added together as unique views.

## Differences and operating limits

- **Version display** shows `v1.0.2` on the port’s main menu. The upstream game shows `v0.12.24`. Ordinary frame comparisons use a temporary reference with the new label and six menu colors. A [separate comparison](Validation.md#independent-version-comparison) keeps the original label with the same six color changes.
- **Menu theme** swaps the red and blue channels of the six shared menu colors. Green, white text and yellow highlights stay the same. The physical Blue button keeps its name. Card artwork, felt choices and separate color keys for strategy and study data are unchanged.
- **StickS3 startup colors** intentionally swap red/red and blue/blue. The [selector](../src/main.blood) assigns 75% to red/red, 7% each to blue/blue, black/charcoal and green/gold, 0.3% to each of the 12 other standard pairs, and 0.4% to purple/magenta. These are per-boot probabilities for a uniform input. The ordinary host suite fixes blue/blue for reproducibility. A separate 340-event test checked all 17 color pairs, each at all 17 cut positions, through the first settlement.
- **Session lifetime** follows the original StickS3 behavior. Boot starts fresh with $1,000, a $5 wager, six decks, Hi-Lo, Off, Fast and 20% sound. Settings, scores, the hand and the shoe live in RAM. New session and Reset training stats are separate operations. Browser saves, legacy checkpoints and the optional in-game dual boot interface are outside the tested scope. [Waveshare](Waveshare.md) starts with black felt and red backs. The external launcher remains separate from the game. The offline host preview uses the StickS3 interface.
- **History and precision** use separate 128-entry histories for play, counts, bets, drills, settled rounds and session first answers. Aggregate counts outlast history rollover. Session analysis stops capturing after 1,000,000 settled rounds or a ledger inconsistency. Blood uses signed 32-bit cents and counters for much of the state, plus double precision for accumulated statistics. The reference uses wider integer types. Both versions reached the $10,000,000 buy-in ceiling and refused a further $1,000 in a separate 146-event menu test. Exceptional balances, very long sessions and rounding near numerical boundaries need separate checks.
- **Study limits** include 675 recorded configurations and four paired reports. A separate development comparison checked 34,629 stored points. Custom studies accept up to 1,024 sessions, 129 checkpoints and 100,000,000 rounds per session. The maximum-input test used a zero balance, so every session stopped before play.
- **Study updates** use the [full scheduler](../src/study_service.blood) when its 528 KiB workspace is available. Progress includes unfinished play. Each published graph contains only complete sessions. The partial-run tests opened the pause controls after 500, 3,900 and 16,600 simulated milliseconds in a 128-session study of 100 rounds per session. Both controllers followed the same schedule through each intermediate screen.
- **StickS3 low-memory fallback** uses the [batch runner](../src/study_runner.blood) if external memory is unavailable. It replays deterministic seeds in groups of checkpoints, starting at the end of the graph. Early updates can show only later points. Stopping or updating can require additional passes. The timing comparisons above do not establish equivalent behavior on that path.
- **Hardware** uses a separate board implementation. Host matches exclude physical debounce and hold thresholds, orientation, panel refresh, actual sound, USB behavior, boot reliability, power draw and long-term operation. A device framebuffer or audio request alone cannot establish what a person saw or heard.

## What the source release includes

The [engine report](Engine.md) explains the sampled rules, state and expected values. The [validation report](Validation.md) separates private comparisons, included tests and device results. The original fonts, sprites, audio and study data require a separately authorized source archive. See the [build guide](Toolchain.md) and [credits and notices](../NOTICE.md).
