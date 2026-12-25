# Blood v1.0.2 engine results against Blackjack Trainer v0.12.24

The Blood engine matched the expected results on the sampled inputs below. The comparison ran on an ARM64 Linux host. The [validation report](Validation.md) separates host comparisons from other tests.

## Method

The Rust reference, comparison harness and comparison scripts are private. This report records their results. The public source includes [Blood unit tests](../src), [board logic tests](../test/board/README.md) and [synthetic installer tests](../test/install.py).

The private harness verified the SHA-256 digests of seven files from the [pinned release](../release.lock.json). The reference covered cards, seats, rules, basic strategy, the game engine and expected values. It excluded persistence, the count tracker adapter and an unused diagnostic. A native reference process produced snapshots. A second process ran the Blood WebAssembly build and compared the results. The firmware links no Rust game code.

The recorded run used Python 3.14.10, Node 26.15.1, Blood 0.0.22 build 8172ba85 and rustc 1.93.0.

## Engine and expected values

| Measurement | Observed result |
| --- | ---: |
| Command snapshots compared | 142,793 |
| Complete rounds | 17,780 |
| Multi-round scenarios | 111 |
| Separate opening deals | 5 |
| Successful cuts, including initial cuts | 1,333 |
| Mid-round discard recoveries | 54 |
| Insurance decisions | 1,401 |
| Insurance accepted | 695 |
| Controlled hits / stands | 7,640 / 10,601 |
| Controlled doubles / splits / surrenders | 3,033 / 2,849 / 1,693 |
| Largest controlled hand count | 4 |
| Extra synthetic two-card contexts | 54,288 |
| Snapshots with at least one evaluated action, including the synthetic contexts | 83,082 |
| Snapshots with a funded split value | 5,886 |

The ordinary runs covered 16,380 rounds in 91 scenarios. They span six rule profiles, one, six and eight decks, 75% and 90% requested penetration, solo play and tables with one or six additional players. All seven seat positions were exercised. Invalid actions, account limits, shuffles, reseeding, and session close were included. The five opening seeds were 0, 1, 109, 0xabcdef0123456789 and 0xffffffffffffffff. Seed 109 produced cut selector 2, cut position 78 and player IDs 2 and 50 against dealer IDs 12 and 42.

The additional 1,400 rounds used 20 deliberately reordered six-deck scenarios. Twos and threes were moved to the end of each complete physical shoe to trigger recovery under seven-seat play. These synthetic cases account for all 54 recoveries.

Each command compares the return value, legal mask, basic recommendation, net, shuffle requirement, 43 engine header words, hands, card IDs, original positions, outcomes and seat ledgers. The final comparison checked 233,893,660 individual values across all five arrays for shoe order, physical identity, original position, zone and exposure. Each negative control changed one bit of the last six-deck entry in a different array. All five were detected. The suite also checks that the engine leaves the UI portion of its arena unchanged.

The expected-value comparisons use the supplied infinite-deck replacement model after the dealer peek. They compare action availability, values rounded to millionths of the original stake and the best-action mask calculated before rounding. The matrix covers every unordered pair of ranks and every dealer rank except non-decision player totals, across six profiles, one- and six-deck settings and four funding or split contexts. An unavailable or underfunded split remains omitted. Re-splitting in the model is evaluated only within a fully funded initial split. A partial analysis carries no best-action claim. These tests do not establish finite-shoe odds or a forecast.

## Practice and reports

The full package snapshot passed all 21 release-mode Blood tests. Tests in the drill and session modules cover target availability, help, replay, history rollover, independent training and session resets, duplicate settlements, ledger checks, insurance and Hi-Lo cost exclusions.

The engine tests compare state and calculations. They do not render menus. The separate controller checks used the [v1.0.2 version label](Validation.md#independent-version-comparison) for the main menu.

The nine regression traces matched **401 of 401** sampled 240 × 135 RGB565 frames, all fields shared by the adapters and cumulative cue counts. They cover the target list, original context, assistance, replay, policy, all 33 drill accuracy pages, twelve history pages, and session reports before and after play. A separate 34-route comparison matched all 865 EV Review checkpoints. Blood stores the chosen expected value and its difference from the best evaluated action in double precision. Cash rounding happens after applying the wager.

Additional private development checks covered the drill generator and session accounting.

- The supplied drill generator and Blood matched on 558 target, profile and boundary combinations. Of those, 468 were available and 90 were rejected. Another 1,200 mixed selections matched across six seeds. A scripted sequence wrapped 128-entry history, excluded assisted errors from missed-question replay and preserved first-attempt scores.
- A deterministic 5,000-round synthetic ledger was compared with the supplied session analysis model. Every round matched on the cumulative result, peak, drawdown, win/loss/push counts, streaks, wager totals and sample standard deviation. Total stakes reached 3,810,952,000 cents. An inconsistent ledger stopped capture.
- Further report checks exercised 280 recorded decisions, 24 wager grades, both assistance buckets, Hi-Lo and partial exclusions, navigation, history rollover and reset. Headless rendering completed for 874 drill frames and 520 report frames. Only the comparison traces above included direct pixel comparisons.

## Custom studies

The [scheduler](../src/study_service.blood) advances at most 64 units per service call. A unit can start a session, play one engine action, record one checkpoint or advance a report calculation. If the balance drops below the minimum bet, the remaining checkpoints retain that balance. Reports normally publish after every 16 completed sessions and at the end. A manual update can publish earlier. Pausing stops play while an outstanding report can finish. Cancelling excludes unfinished play from the graph.

With the full workspace, the host tests matched all 2,932 events in 46 timed routes and all 1,443 events in nine partial-run routes. Each adapter received identical inputs and waits, with one service call per simulated step of up to 10 ms. [Coverage](Coverage.md) explains the sampling limits and the smaller fallback runner.

## Limits

The controller tests used logical events at simulated times and checked rendered bytes and requested sound cues. Physical switches, LCD output, speaker audio, storage, power loss, boot and real-time performance are outside this suite. The comparisons cover only the declared routes and seeds. They do not demonstrate universal gameplay or presentation parity.

The Blood arena stores chip balances and counts as signed 32-bit words. The upstream engine uses wider counters and balances. Very large winnings or extremely long sessions can exceed the port's representation. Session stakes and costs use double-precision accumulators, while the original session model uses wider integer moments for dispersion. For custom study uncertainty, Blood sums squared differences from the first sample in double precision. The reference uses 128-bit integer sums before conversion. Results near a rounding boundary can differ.
