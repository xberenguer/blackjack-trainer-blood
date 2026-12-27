# Blackjack Trainer in Blood · Trace a true count

**Why does the quiz accept −5 when the strategy code uses −4?** The [true count question](../README.md#count-practice-three-separate-skills) gives you a half-deck estimate. The Hi-Lo strategy calculates true count from the exact number of undealt cards.

The [count grading test](../src/practice_tests.blood#L3-L23) sets up a [six-deck shoe](../src/engine.blood#L97-L99) with 175 cards gone, 174 faces observed and a running count of −13. That leaves **312 − 175 = 137 cards**. Why subtract 175? [Burning a card](../src/engine_shoe.blood#L126-L131) reduces the cards left, while [`observe`](../src/play.blood#L3-L17) counts only exposed faces.

## Compare the three calculations

| Where to look | Calculation at this position | Result |
| --- | --- | ---: |
| [Count info on StickS3](../src/practice_display.blood#L34-L60) | Show −13 × 52 ÷ 137 to two decimal places. | −4.93 |
| [Strategy helper `tc`](../src/play.blood#L18) | Truncate −13 × 52 ÷ 137 toward zero. | −4 |
| [True count quiz](../src/practice.blood#L96-L132) | `practice_half(137)` gives 5 half decks. Divide −13 by the [2.5 decks shown](../src/practice_display.blood#L84-L94) and truncate −5.2 toward zero. | −5 |

The test checks the quiz grade. The other two values above come from applying the linked calculations to the same inputs.

## Can a second press change the grade?

Five Grey taps take the answer from 0 to −5. Pressing both buttons submits it as [`CHORD`](../src/main.blood#L120-L123). The test calls [`practice_event`](../src/practice.blood#L222-L230) directly to check what happens next.

1. **Repeat `CHORD` on the result screen.** Blood ignores it. The question total stays at one.
2. **Tap Grey to retry, then submit zero.** The first result already revealed the answer. [`practice_grade`](../src/practice.blood#L75-L94) records the retry as assisted. After two attempts, [accuracy](../src/practice_display.blood#L144-L160) still reads 1 / 1.

On StickS3, [`poll_keys`](../device/platform.c#L156-L174) checks [`app_combo`](../app.c#L26) first. Only the [count answer screen](../src/state.blood#L136-L138) enables the two-button submission. The duplicate event above tests the Blood handler itself.

## Run the Blood tests

After [setting up the host tools](Toolchain.md#use-an-existing-installation), run the [offline tests](Toolchain.md#run-the-included-tests-offline) from the repository root. The Blood tests need neither a board nor the original asset archive.

```bash
mkdir -p "$BUILD"
blood --db "$BUILD/db" test --release
```

For a case where the cards change, see the [partial deal test](../src/session_tests.blood#L75-L98). Seeing a count can assist a hand even when it no longer matches the quiz position. The [validation report](Validation.md#version-103) separates the 1.0.3 host checks from earlier physical board results.
