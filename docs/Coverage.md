# Blood v1.0.0 coverage against Blackjack Trainer 0.12.24

The comparison target is the M5Stack StickS3 edition of xberenguer/blackjack-trainer, revision `60b75ea58fa9351d547349acd54545d49a634e3b`. The [importer](../tools/source.py) checks the archive digest and revision. The package implements the game, interface, graphics, exercises, analysis and study runner in Blood. The StickS3 build also uses C and assembly for board support and a small runtime. The Rust reference ran in a separate host process. The comparison harness and its scripts are private. This release includes the results and the [Blood source and unit tests](../src).

This report covers deterministic host comparisons. The [validation report](Validation.md) lists separate checks on the installed v1.0.0 firmware. Agreement on the sampled routes leaves other inputs and timings unverified.

## Teaching modes

Each row covers 24 settled rounds. Each of four seeds was played for three rounds solo and three rounds with two additional seats. Every checkpoint in the table matched the reference on all shared fields, the requested audio clip sequence and the full 240 × 135 RGB565 frame.

| Mode | Matching checkpoints | Behavior exercised and limits |
| --- | ---: | --- |
| Off | 282 / 282 | Ordinary table play, including dealing and settlement. Live card choices leave training scores alone. Separate optional exercises still have their own scoring. |
| Test | 341 / 341 | First legal answers and automatic review after settlement. A hand with no recorded decision can end without a review. The sample does not cover every possible hand length or exit during the review delay. |
| Coach | 387 / 387 | Mistakes pause before acting. Both choices preserve the original grade. A separate regression exits the check, changes mode and acts again on the same decision. The sample leaves some rule, threshold and affordability combinations untested. |
| Guide | 306 / 306 | Live advice, dealer rules and displayed counts. Guide decisions are assisted. Separate split tests cover the two-second reveal at both speeds. Real display dwell and button timing depend on the board. |

Basic and Hi-Lo are selectable separately from the teaching mode. One-deck play uses Basic decisions. The Hi-Lo policy uses exposed faces and the undealt card count, truncates the true count toward zero, and retains the running-count exceptions. It applies the insurance index only when insurance is affordable. The policy is a set of named indices, with no claim of exact remaining-shoe optimization.

## Other tested features

| Area | Evidence | Boundary |
| --- | --- | --- |
| Table, rules and money | The [engine comparison](Engine.md) recorded 142,793 matching command snapshots and 17,780 complete rounds. It covers single and multi-deck shoes, all seats, naturals, insurance, doubling, surrender, splits to four hands, funding and recovery. | Six engine profiles include a legacy profile. The visible preset picker offers five. Artificial shoe arrangements triggered the 54 discard recoveries. Large arrays were compared by digest. |
| Menus and preferences | The menu sweep matched 4,823 events across 303 traces covering setup, seats, controls, brightness, rotation, sound categories, auditions, colors and speed. | Selected routes compare the logical settings and requested sounds. Physical switches, light levels and speaker output require separate checks. |
| Count and wager practice | The practice sweep matched 2,812 events across 112 traces. It covers running count, remaining decks, true count, repeat attempts, aid, predeal prompts, the editable example ramp and manual bets. | Assisted answers are separate. Example bets describe the configured ramp. The suite samples checkpoint histories and thresholds. |
| Deviation drills and session reports | Nine traces matched 401 events across target selection, help, replay, history, accuracy pages and reports before and after play. | Drill contexts are synthetic. Session summaries describe settled play. Their normal reference bands do not predict future profit. |
| Action values and review | The engine suite also checks 54,288 two-card contexts, legal action values and best-action masks. | The supplied model assumes infinite-deck replacement after the peek. Split analysis requires a fully funded initial split. Hi-Lo and incomplete estimates are excluded from fixed-odds cost comparisons. Stored values have millionth-unit precision. |
| Graphics, cards and reference material | The graphics tests matched 2,516 drawing and measurement cases. They include card faces and backs, text, clipping, list controls, 150 strategy views including zoom, 15 count pages and profile-dependent guides. | Pixel agreement is measured in memory. It cannot establish color accuracy or legibility on an actual panel. |
| Expected results | The study suite matched 2,568 events across 65 traces. Cases include recorded plans, the six-part risk lesson, graph inspection, manual scales, clipping, completed custom runs, uncertainty and window replay. | A separate check matched 981 graph and report frames after stopping, updating or resuming. It compares equal numbers of completed sessions. Elapsed time and in-progress screens can differ. |

Additional regression traces matched 168 checkpoints, including refill after a full-bankroll loss, Coach exits, split reveals and opening shortcuts. Test counts include repeated pages and overlapping routes. They should not be added together as unique views.

## Differences and operating limits

- **Version display** shows `v1.0.0` on the port’s main menu. The upstream game shows `v0.12.24`. The private test harness changed only the main-menu label in a temporary reference copy for ordinary frame comparisons. A [separate comparison](Validation.md#independent-version-comparison) kept the unmodified renderer and checked both label images explicitly.
- **Startup colors** intentionally swap red/red and blue/blue. The [selector](../src/main.blood) assigns 75% to red/red, 7% each to blue/blue, black/charcoal and green/gold, 0.3% to each of the 12 other standard pairs, and 0.4% to purple/magenta. These are per-boot probabilities for a uniform input. Host comparisons fix blue/blue for reproducibility.
- **Session lifetime** follows the original StickS3 behavior. Boot starts fresh with $1,000, a $5 wager, six decks, Hi-Lo, Off, Fast and 20% sound. Settings, scores, the hand and the shoe live in RAM. New session and Reset training stats are separate operations. Browser saves, legacy checkpoints, dual boot and the round Waveshare interface are outside this target. The offline host preview uses the StickS3 interface.
- **History and precision** use separate 128-entry histories for play, counts, bets, drills, settled rounds and session first answers. Aggregate counts outlast history rollover. Session analysis stops capturing after 1,000,000 settled rounds or a ledger inconsistency. Blood uses signed 32-bit cents and counters for much of the state, plus double precision for accumulated statistics. The reference uses wider integer types. Exceptional balances, very long sessions and rounding near numerical boundaries need separate checks.
- **Studies** support 675 recorded configurations plus four paired reports. A separate development comparison checked 34,629 stored points across those selections. Custom inputs allow 1,024 sessions, 129 checkpoints and a round limit of 100,000,000 per session. The maximum-input test starts with zero balance, so all sessions stop immediately. The [Blood runner](../src/study_runner.blood) replays the same seeds in batches of checkpoints to fit 1,024 sample values in RAM. It fills later checkpoints first. Automatic progress updates may show only the latest points. An explicit stop or update freezes the completed sessions and rebuilds the earlier points for exactly that group. Resuming can require a further replay to restore the endpoint samples. This trades processing time for memory.
- **Early study results** were checked by pausing a 128-session run of 100 rounds after 15, 31 and 64 sessions. For Stop and Update, the test compares each graph position and the report pages against an independent reference run of that size. For Resume, it compares against all 128 sessions. The simulated waits select repeatable Blood checkpoints. Different work schedules mean a stop at the same wall time can select a different number of sessions on the two implementations.
- **Hardware** uses a separate board implementation. Host matches exclude physical debounce and hold thresholds, orientation, panel refresh, actual sound, USB behavior, boot reliability, power draw and long-term operation. A device framebuffer or audio request alone cannot establish what a person saw or heard.

## What the source release includes

The [engine report](Engine.md) explains the sampled rules, state and expected values. The [validation report](Validation.md) separates private comparisons, included tests and device results. The original fonts, sprites, audio and study data require a separately authorized source archive. See the [build guide](Toolchain.md) and [credits and notices](../NOTICE.md).
