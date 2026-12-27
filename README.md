# Blackjack Trainer in Blood

<p>
  <a href="https://xn--sg8hhb.ws/flasher/?project=blackjack-blood"><img src="docs/media/links/install.png" alt="Install Blackjack Trainer in Blood on a device" width="218" height="48"></a>
  <a href="https://xberenguer.github.io/blackjack-trainer-blood/"><img src="docs/media/links/play.png" alt="Play in your browser" width="220" height="48"></a>
</p>

Play blackjack with two buttons. Practice [basic strategy](#basic-and-hi-lo-strategies) and [Hi-Lo card counting](#count-practice-three-separate-skills). Coach pauses before a mistake. Test lets you finish the round before reviewing your decisions. All chips are virtual.

This [two-device build](CHANGELOG.md) is a standalone [Blood](https://github.com/anomalyco/blood) port of [xberenguer’s Blackjack Trainer](https://github.com/xberenguer/blackjack-trainer/tree/v0.12.24). The game, strategy, drills, menus and drawing code are written in Blood. They run natively on two ESP32-S3 boards, the M5Stack StickS3 and Waveshare AMOLED 1.75C. The [browser game](https://xberenguer.github.io/blackjack-trainer-blood/) runs the StickS3 layout through WebAssembly.

**Version 1.0.3** · [Releases](https://github.com/xberenguer/blackjack-trainer-blood/releases) · [How to install](docs/Install.md) · [How it was tested](docs/Validation.md)

To deal your first hand, press **Blue twice** on StickS3 or in the browser. On Waveshare, press **Left twice**.

The [web flasher](https://xn--sg8hhb.ws/flasher/?project=blackjack-blood) is in preview. Open it in desktop Chrome or Edge and choose your board. Check that the project says **Blackjack Trainer in Blood** before connecting.

| M5Stack StickS3 | Waveshare AMOLED 1.75C |
| :---: | :---: |
| <a href="docs/media/compare/stick-table.png"><img src="docs/media/compare/stick-table.png" alt="StickS3 showing 2♥ and Q♦ against 5♥ on red felt with a red Stardust back" width="300" /></a> | <a href="docs/media/compare/waveshare-table.png"><img src="docs/media/compare/waveshare-table.png" alt="Waveshare round layout showing the same hand in red" width="300" /></a> |
| **240 × 135** · Grey and Blue | **466 × 466** · Right and Left |
| [Install on StickS3](https://xn--sg8hhb.ws/flasher/?project=blackjack-blood&device=sticks3) · [Test results](docs/Validation.md) | [Install on Waveshare](https://xn--sg8hhb.ws/flasher/?project=blackjack-blood&device=waveshare175c) · [Test results](docs/Validation.md#waveshare-175c) |

The pictures use red felt and red Stardust backs. On StickS3 that pair comes up **75%** of the time. You can [choose your own colors](#display) during play. Select a picture to enlarge it.

Both columns show the Blood game rendered on a computer with synthetic hands. Waveshare starts with black felt and red backs. Select red in Display to match the examples. See [how the port works](docs/Implementation.md) and [what has been tested](docs/Validation.md).

## Find a topic

- [First hand](#first-installation-and-returning-players) · [Insurance](#why-insurance-appears-automatically) · [Controls](#two-buttons-different-contexts) · [Main menu](#the-main-menu)
- [Training modes, strategy and scoring](#choose-teaching-policy-and-aids-separately) · [Live counts](#count-display-and-assistance)
- [Count practice](#count-practice-three-separate-skills) · [Wager practice](#wager-practice-example-ramp-arithmetic) · [Deviation drills](#deviation-drills-focused-synthetic-decisions)
- [Action EV and EV review](#action-ev-and-ev-review) · [Rules and seating](#table-setup-shoe-and-manual-money-controls)
- [Session reports](#session-totals-and-analysis) · [Long-run bankroll charts](#expected-results)
- [Settings](#settings-sound-display-and-speed) · [Startup colors](#sticks3-startup-colors) · [What survives a restart](#save-and-resume)
- [Three training paths](#three-suggested-training-paths) · [Glossary](#trainer-glossary) · [Rules and model scope](#rules-and-model-scope)
- [Build and validation](#build-and-validation) · [Trace a count in Blood](docs/engineering.md) · [Browser version](#play-in-your-browser) · [Credits](NOTICE.md)

## First installation and returning players

Press **Blue twice** on StickS3 or **Left twice** on Waveshare. The first press accepts the cut. The second clears the burn notice and deals the first hand. To move the cut before accepting it, tap Grey or Right.

You start with **$1,000**, a **$5** wager and training **Off**. The default table uses six decks, a dealer who hits soft 17, double after split, late surrender, 3:2 blackjack, $5–$500 limits and a 75% dealer cut. The defaults are **Hi-Lo**, **Fast** and **20% volume**. The count stays hidden during ordinary play. Guide shows both the running and true counts.

Each restart starts a fresh session. The [original player guide](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/wiki.md) covers basic strategy and counting. On the device, open **Charts & guide** for strategy charts, lessons and simulated results.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| 1. Accept or move the player cut | <a href="docs/media/screens/cut.png"><img src="docs/media/screens/cut.png" alt="StickS3 — 1. Accept or move the player cut" width="240" /></a> | <a href="docs/media/screens/waveshare/cut.png"><img src="docs/media/screens/waveshare/cut.png" alt="Waveshare — 1. Accept or move the player cut" width="240" /></a> |
| 2. Confirm the burn notice with Blue or Left | <a href="docs/media/screens/burn.png"><img src="docs/media/screens/burn.png" alt="StickS3 — 2. Confirm the burn notice with Blue" width="240" /></a> | <a href="docs/media/screens/waveshare/burn.png"><img src="docs/media/screens/waveshare/burn.png" alt="Waveshare — 2. Confirm the burn notice with Left" width="240" /></a> |

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/deal.gif"><img src="docs/media/deal.gif" alt="StickS3 — Two Blue presses into a hand at Fast speed" width="240" /></a> | <a href="docs/media/screens/waveshare/deal.gif"><img src="docs/media/screens/waveshare/deal.gif" alt="Waveshare — Two Left presses into a hand at Fast speed" width="240" /></a> |

*The two presses and the Fast deal, shown with the same cards in both layouts.*

## Why insurance appears automatically

When the dealer shows an ace, the table offers insurance even with training **Off**. Tap **Grey** to switch between **DECLINE** and **YES**. Tap **Blue** to confirm. Insurance costs half your original wager and pays 2:1 profit if the dealer has blackjack. You need enough chips to take it. With a ten showing, the dealer checks for blackjack without offering insurance.

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/screens/table-insurance.png"><img src="docs/media/screens/table-insurance.png" alt="StickS3 — Grey changes the insurance choice and Blue confirms it" width="240" /></a> | <a href="docs/media/screens/waveshare/table-insurance.png"><img src="docs/media/screens/waveshare/table-insurance.png" alt="Waveshare — The ace-up insurance choice appears on the table. Right changes the choice and Left confirms it" width="240" /></a> |

*At a $5 wager, insurance costs $2.50.*

In Guide, the StickS3 shows the recommendation above the two choices. **INSURE?** stays on screen until you decide. The round layout puts advice below the choices. In both layouts you can follow the advice or play your own choice.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Ordinary insurance | <a href="docs/media/insurance-off.png"><img src="docs/media/insurance-off.png" alt="StickS3 — Insurance without advice" width="240" /></a> | <a href="docs/media/screens/waveshare/insurance-off.png"><img src="docs/media/screens/waveshare/insurance-off.png" alt="Waveshare — Insurance without advice" width="240" /></a> |
| Guide with Decline selected | <a href="docs/media/insurance-guide-decline.png"><img src="docs/media/insurance-guide-decline.png" alt="StickS3 — Guide with Decline highlighted" width="240" /></a> | <a href="docs/media/screens/waveshare/insurance-guide-decline.png"><img src="docs/media/screens/waveshare/insurance-guide-decline.png" alt="Waveshare — Guide with Decline highlighted" width="240" /></a> |
| Guide with Yes selected | <a href="docs/media/insurance-guide-yes.png"><img src="docs/media/insurance-guide-yes.png" alt="StickS3 — Guide with Yes highlighted" width="240" /></a> | <a href="docs/media/screens/waveshare/insurance-guide-yes.png"><img src="docs/media/screens/waveshare/insurance-guide-yes.png" alt="Waveshare — Guide with Yes highlighted" width="240" /></a> |

*The three examples use the same hand in each column. The StickS3 shows 5♣ and 2♣ against A♥. The round display shows 10♣ and 2♥ against A♣.*

## Two buttons, different contexts

**Grey** moves through choices and **Blue** selects. The button names follow the StickS3 hardware, even with the red menus. With the Waveshare buttons at the top, **Right** corresponds to Grey and **Left** to Blue.

A **tap** is a short press and release. A **hold** takes about 0.85 seconds. Release both buttons after boot. When a hold triggers a shortcut, lifting your finger ends the shortcut without another tap.

| Where you are | Grey tap | Blue tap |
| --- | --- | --- |
| Player cut | Move the cut marker | Accept the cut |
| Burn notice | Keep the notice visible | Confirm and deal |
| Your turn | Hit | Stand |
| Insurance | Switch choices | Confirm the highlighted choice |
| Ready or single-hand result | Choose a wager | Deal or open a pending Coach review |
| Split-hand results | Review the next hand | Deal or open a pending Coach review |
| Menus | Move down, wrapping to the first row | Open a row or change its value |
| Most reports | Next page, category or record | Return to the screen named in the footer |
| Count question | Decrease the answer | Increase the answer |
| Volume or brightness | Lower the level | Raise the level |

**At the opening cut**, hold Blue to choose 1, 6 or 8 decks. Hold Grey once for 100% volume. Subsequent holds alternate between 10% and 100%. The percentage appears briefly with a preview click when sound is on. A short Grey tap still moves the cut marker.

**After the cut**, hold Grey to open the menu. Select **Back** to move up one level, or hold Grey in a menu to go straight back to the game. Returning to play cancels an unfinished exercise. Reopening it preserves any help you saw and any answer already scored.

**At the table**, hold Blue to cycle **Off → Test → Coach → Guide → Off**. Changing mode during a Coach check leaves the pending action unplayed. In the Volume editor, holding Blue plays a sample deal instead.

**Press both buttons together** to submit a count answer once. Elsewhere this combination has no play action. Use Grey and Blue separately for bet sizing and deviation drills.

In the **offline Blood preview**, use **←** or **G** for Grey and **→** or **B** for Blue. Hold the key for the same shortcuts. You can also tap the buttons below the 240 × 135 game screen or focus a button and press Enter or Space.

Open **Charts & guide → Controls** for six pages on taps, holds, quizzes, opening shortcuts and charts. **Training modes** in the same menu explains all four modes.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Tap controls on the device | <a href="docs/media/screens/controls-00.png"><img src="docs/media/screens/controls-00.png" alt="StickS3 — Tap controls on the device" width="240" /></a> | <a href="docs/media/screens/waveshare/controls-00.png"><img src="docs/media/screens/waveshare/controls-00.png" alt="Waveshare — Tap controls on the device" width="240" /></a> |
| Hold shortcuts and the four-mode cycle | <a href="docs/media/screens/controls-02.png"><img src="docs/media/screens/controls-02.png" alt="StickS3 — Hold shortcuts and the four-mode cycle" width="240" /></a> | <a href="docs/media/screens/waveshare/controls-02.png"><img src="docs/media/screens/waveshare/controls-02.png" alt="Waveshare — Hold shortcuts and the four-mode cycle" width="240" /></a> |

## Reading the table

Look at the dealer’s exposed card at the top, your cards below it and the chip balance and bet on the right. During ordinary play you work out the hand total yourself. The face-down dealer card and unseen burn stay out of reviews and the running count until exposed.

Watch the deal before acting. With other seats enabled, you see their hands in order. Each new face gets time on screen before the game changes hands, moves to the dealer or shows the result. Play, count quizzes and advice wait for the reveal to finish. Fast mode shortens the wait while keeping every visible card. Returning from a menu restarts the display time for the current card.

In Test, the result appears before the automatic review. After a split, the current hand can have a different outcome from the round as a whole. Open **Table → Review cards** to see the exposed hands in sequence. A brief message confirms each change of training mode.

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/screens/table-result.png"><img src="docs/media/screens/table-result.png" alt="StickS3 — Hand result with the cards, bankroll and wager" width="240" /></a> | <a href="docs/media/screens/waveshare/table-result.png"><img src="docs/media/screens/waveshare/table-result.png" alt="Waveshare — Hand result with the cards, bankroll and wager" width="240" /></a> |

*The result stays beside the cards. Open the menu for the full report.*

### The main menu

Hold Grey at the table. During a hand, any legal **DOUBLE**, **SPLIT** or **SURRENDER** actions appear ahead of the seven regular entries.

| Entry | What it opens |
| --- | --- |
| Back to game | Return to the table, cut or review. |
| Bet | Choose a fixed or custom wager between rounds. |
| Training | Set a mode or strategy, practice a skill, check your scores or get advice. |
| Charts & guide | Browse strategy charts, lessons, simulations and controls. |
| Table | Set up the table, check the rules and shoe, or review exposed cards. |
| Session | View results, reports and bankroll, or start a new session. |
| Settings | Adjust the display, sound and speed. |

A **>** opens another screen. A setting you can change in place shows its current value. Grey moves down and wraps around, Blue selects, and **Back** returns to the previous list with the parent row selected. Hold Grey to return to play.

The StickS3 fits up to five complete rows. A dimmed row at the bottom hints at the next choice. The round layout fits up to seven.

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/reference/menu-main-sticks3.png"><img src="docs/media/reference/menu-main-sticks3.png" alt="StickS3 — Main menu" width="240" /></a> | <a href="docs/media/reference/menu-main-waveshare.png"><img src="docs/media/reference/menu-main-waveshare.png" alt="Waveshare — Main menu" width="240" /></a> |

The [original menu map](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/MENUS.md) includes screenshots from earlier versions. Follow the labels on the Blood screens when they differ.

## Choose teaching, policy and aids separately

You can practice Hi-Lo without seeing the count, or display a count while playing Basic. The following settings work independently.

| Setting | What it controls | Where to find it |
| --- | --- | --- |
| Mode | When the trainer teaches or grades | Training → Mode, or hold Blue at the table |
| Strategy | Which rules determine the recommended play | Training → Strategy, between rounds |
| Count display | Whether to show the running count, both counts or neither | Training → Live counts |
| Action EV | The estimated return of each legal move | Training → Advice & EV → Action EV or EV review |

### Off · ordinary play

Every boot starts in **Off**. Press Blue twice to cut and deal. Tap Grey to hit or Blue to stand. The trainer skips hand grading and automatic coaching. Rules, bets and optional exercises remain available. Switching to Off leaves earlier scores in place.

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/screens/table-player.png"><img src="docs/media/screens/table-player.png" alt="StickS3 — Off keeps the playing table free of advice and count aids by default" width="240" /></a> | <a href="docs/media/screens/waveshare/table-player.png"><img src="docs/media/screens/waveshare/table-player.png" alt="Waveshare — Off keeps the playing table free of advice and count aids by default" width="240" /></a> |

*Off starts with advice and counts hidden.*

### Test · answer first and review after the hand

Test records your first legal choice at each decision and lets you finish the round. When there are choices to review, **ROUND REVIEW** opens automatically after the last cards and result appear. The first page shows correct answers, errors, assisted decisions and the net result. Grey steps through the decisions. Blue returns to the table. Take as long as you need.

Try a hand without opening a hint. Compare your choices with the selected strategy at the end. A winning hand can still include a strategy mistake.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| 1. Automatic after-round summary | <a href="docs/media/screens/round-review.png"><img src="docs/media/screens/round-review.png" alt="StickS3 — 1. Automatic after-round summary" width="240" /></a> | <a href="docs/media/screens/waveshare/round-review.png"><img src="docs/media/screens/waveshare/round-review.png" alt="Waveshare — 1. Automatic after-round summary" width="240" /></a> |
| 2. Grey advances to the recorded decision | <a href="docs/media/screens/round-review-decision.png"><img src="docs/media/screens/round-review-decision.png" alt="StickS3 — 2. Grey advances to the recorded decision" width="240" /></a> | <a href="docs/media/screens/waveshare/round-review-decision.png"><img src="docs/media/screens/waveshare/round-review-decision.png" alt="Waveshare — 2. Right advances to the recorded decision" width="240" /></a> |

### Coach · pause before a mistake

Coach records your first choice. If it differs from the selected strategy, **COACH CHECK** pauses the hand before the move. Read the recommended action, your original choice and the short rule for this dealer card.

**Use best action** is highlighted. Press Blue to follow the recommendation, or Grey then Blue to **Play my choice**. The original grade stays on record either way. Correct moves continue immediately. Changing modes exits the check without playing the pending move.

When a Coach round has decisions to review, the result waits for Blue. The review uses the cards, rules, legal actions and count at the time you chose. Count-based explanations include the running count, true count and applicable dealer card.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| 1. Review your choice before playing it | <a href="docs/media/learning-0.12.23/sticks3/coach-check.png"><img src="docs/media/learning-0.12.23/sticks3/coach-check.png" alt="StickS3 — 1. Review your choice before playing it" width="240" /></a> | <a href="docs/media/learning-0.12.23/waveshare/coach-check.png"><img src="docs/media/learning-0.12.23/waveshare/coach-check.png" alt="Waveshare — 1. Review your choice before playing it" width="240" /></a> |
| 2. Review the saved decision after the round | <a href="docs/media/learning-0.12.23/sticks3/coach-review.png"><img src="docs/media/learning-0.12.23/sticks3/coach-review.png" alt="StickS3 — Coach review using the decision’s saved rules and count" width="240" /></a> | <a href="docs/media/learning-0.12.23/waveshare/coach-review.png"><img src="docs/media/learning-0.12.23/waveshare/coach-review.png" alt="Waveshare — Coach review using the decision’s saved rules and count" width="240" /></a> |

### Guide · learn with advice visible

Guide shows the recommended move alongside your hand and the dealer’s card. Read specific cases first, then **all others**. **Always** covers every dealer upcard for the current hand and legal moves. Hi-Lo recommendations use the exposed cards. By default, the running count and true count appear together below **BET**.

Each new split-hand card stays visible for **two seconds** in Guide, even at Fast speed. **DEALING** appears during the reveal, followed by the advice. **BUST**, **DOUBLE** and **21** identify those outcomes.

Visible advice marks a choice as assisted. Try learning a soft hand in Guide, then switch to Test with normal counts hidden to practice it independently. For wager questions, open **Training → Practice → Bet sizing**.

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/learning-0.12.23/sticks3/table-guide.png"><img src="docs/media/learning-0.12.23/sticks3/table-guide.png" alt="StickS3 — Current Guide showing a recommendation, explanation and counts" width="240" /></a> | <a href="docs/media/learning-0.12.23/waveshare/table-guide.png"><img src="docs/media/learning-0.12.23/waveshare/table-guide.png" alt="Waveshare — Current Guide showing a recommendation, explanation and counts" width="240" /></a> |

*Guide puts the count below the bet and the recommended move beside the hand.*

### Basic and Hi-Lo strategies

**Basic** uses your exposed hand, the dealer’s upcard, the table rules, the available moves and the chips you can commit.

**Hi-Lo** starts with Basic and applies the **BJA2018 Hi-Lo** indices on six- and eight-deck tables. An index is a count threshold that can change the play. Hands without an applicable index keep the Basic recommendation. Splitting and surrender take priority where the rules call for them. Hi-Lo recommends insurance at a true count of +3 or higher when you can afford it. One-deck play uses the single-deck Basic chart.

Keep a **running count (RC)** by adding the value of each exposed face.

| Exposed face | Change to RC |
| --- | ---: |
| 2, 3, 4, 5, 6 | +1 |
| 7, 8, 9 | 0 |
| 10, J, Q, K, A | −1 |

For the **true count (TC)**, divide RC by the number of undealt decks. Drop the fractional part toward zero for strategy decisions. With two decks left, RC +5 gives +2.5 and uses +2. RC −1 gives −0.5 and uses 0. Some zero-boundary rules use the sign of RC directly.

Guide shows the integer TC on the StickS3. The normal count display can show a decimal. The burn reduces the number of cards left without adding its hidden face to RC. See the [count conventions and sources](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/count-reference.md).

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Mode and Strategy are separate selections | <a href="docs/media/screens/training.png"><img src="docs/media/screens/training.png" alt="StickS3 — Mode and Strategy are separate selections" width="240" /></a> | <a href="docs/media/screens/waveshare/training.png"><img src="docs/media/screens/waveshare/training.png" alt="Waveshare — Mode and Strategy are separate selections" width="240" /></a> |
| Check the count threshold for a drill | <a href="docs/media/screens/deviation-reference-00.png"><img src="docs/media/screens/deviation-reference-00.png" alt="StickS3 — Check the count threshold for a drill" width="240" /></a> | <a href="docs/media/screens/waveshare/deviation-reference-00.png"><img src="docs/media/screens/waveshare/deviation-reference-00.png" alt="Waveshare — Check the count threshold for a drill" width="240" /></a> |

### Count display and assistance

Open **Training → Live counts**. **Normal play** affects Off, Test and Coach together. **Guide mode** has its own setting. Each cycles **Off → RC → RC + TC**. Normal play starts at Off and Guide starts at RC + TC.

The trainer remembers help you saw for the current decision or exercise. Guide advice, visible counts, hints, live EV and answer references can mark an attempt assisted. Opening hand history or EV review during an unresolved decision also counts as help. Shoe information reveals how far you have played through the decks. Looking up a result and reopening the same question keeps that assistance on record.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Count info shows current values | <a href="docs/media/screens/count-info.png"><img src="docs/media/screens/count-info.png" alt="StickS3 — Count info shows current values" width="240" /></a> | <a href="docs/media/screens/waveshare/count-info.png"><img src="docs/media/screens/waveshare/count-info.png" alt="Waveshare — Count info shows current values" width="240" /></a> |
| History marks assisted answers | <a href="docs/media/screens/count-history.png"><img src="docs/media/screens/count-history.png" alt="StickS3 — History marks assisted answers" width="240" /></a> | <a href="docs/media/screens/waveshare/count-history.png"><img src="docs/media/screens/waveshare/count-history.png" alt="Waveshare — History marks assisted answers" width="240" /></a> |

### Accuracy and first-answer rules

Open **Training → Progress → Hand play → Accuracy**. Grey cycles through overall accuracy, hard totals, soft totals, pairs and insurance. Blue returns. In **Correct X / Y**, the denominator counts only independent answers, both right and wrong. Assisted attempts have their own total. Until you answer independently, there is no independent accuracy to report.

The first legal submission records your hand, the rules, strategy, count, chosen action, assistance and any available EV estimate. Invalid input leaves the question open. Corrections, replays and mode changes preserve the first answer.

**Hand play → History** shows your choices and the recommendations. **Training → Advice & EV → Hint** gives advice once the cards are visible in a training mode and marks that decision assisted. Blue returns to the parent menu.

Each exercise keeps the latest 128 entries. Totals also include earlier attempts since the last reset. Use **Training → Progress → Reset training stats** between rounds to clear the scores and histories.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Unassisted accuracy and assisted totals are separate | <a href="docs/media/screens/training-stats-00.png"><img src="docs/media/screens/training-stats-00.png" alt="StickS3 — Unassisted accuracy and assisted totals are separate" width="240" /></a> | <a href="docs/media/screens/waveshare/training-stats-00.png"><img src="docs/media/screens/waveshare/training-stats-00.png" alt="Waveshare — Unassisted accuracy and assisted totals are separate" width="240" /></a> |
| Review retains the original choice and recommendation | <a href="docs/media/screens/training-review.png"><img src="docs/media/screens/training-review.png" alt="StickS3 — Review retains the original choice and recommendation" width="240" /></a> | <a href="docs/media/screens/waveshare/training-review.png"><img src="docs/media/screens/waveshare/training-review.png" alt="Waveshare — Review retains the original choice and recommendation" width="240" /></a> |

## Count practice (three separate skills)

After the deal or draw finishes, open **Training → Practice → Counting**. The trainer holds the shoe still while you answer. The questions use only information available at this point in play.

| Skill | What to enter |
| --- | --- |
| Running count | The exact integer you have kept since the shuffle. |
| Decks remaining | Compare the remaining stack with a one-deck stack. Answer in half-deck steps. Estimates within **0.5 deck** of the actual remainder count as correct. |
| True count | Divide your RC by the **half-deck estimate shown in the question**. Drop the fractional part toward zero. |

Tap Grey to decrease the number and Blue to increase it. **Press both buttons together to submit.** The result shows your answer and the reference. Deck questions include the tolerance, and true count questions show the arithmetic. Grey tries the same skill again. Blue returns to the practice menu.

For example, with RC +6 and 2.5 decks shown, enter **+2**. The quotient is +2.4. The live count can show a different decimal because it uses the exact number of cards remaining.

Hold Grey to cancel a question. **Training → Live counts → Count info** shows RC, decimal TC and decks left. Looking there before trying the same position counts as assistance. **Training → Progress → Counting** holds overall and individual accuracy, plus a history of your answers, reference values and grades.

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/screens/count-practice.png"><img src="docs/media/screens/count-practice.png" alt="StickS3 — Choose a skill at the current point in the shoe" width="240" /></a> | <a href="docs/media/screens/waveshare/count-practice.png"><img src="docs/media/screens/waveshare/count-practice.png" alt="Waveshare — Choose a skill at the current point in the shoe" width="240" /></a> |

*Choose a skill to practice at the current position in the shoe.*

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Enter the RC and press both buttons to submit | <a href="docs/media/screens/count-answer-running.png"><img src="docs/media/screens/count-answer-running.png" alt="StickS3 — Enter the RC and press both buttons to submit" width="240" /></a> | <a href="docs/media/screens/waveshare/count-answer-running.png"><img src="docs/media/screens/waveshare/count-answer-running.png" alt="Waveshare — Enter the RC and press both buttons to submit" width="240" /></a> |
| The result preserves your answer and the reference | <a href="docs/media/screens/count-result-running.png"><img src="docs/media/screens/count-result-running.png" alt="StickS3 — The result preserves your answer and the reference" width="240" /></a> | <a href="docs/media/screens/waveshare/count-result-running.png"><img src="docs/media/screens/waveshare/count-result-running.png" alt="Waveshare — The result preserves your answer and the reference" width="240" /></a> |
| Deck estimation uses its own visual question | <a href="docs/media/screens/count-answer-decks.png"><img src="docs/media/screens/count-answer-decks.png" alt="StickS3 — Deck estimation uses its own visual question" width="240" /></a> | <a href="docs/media/screens/waveshare/count-answer-decks.png"><img src="docs/media/screens/waveshare/count-answer-decks.png" alt="Waveshare — Deck estimation uses its own visual question" width="240" /></a> |
| TC conversion supplies the divisor for this question | <a href="docs/media/screens/count-answer-true-count.png"><img src="docs/media/screens/count-answer-true-count.png" alt="StickS3 — TC conversion supplies the divisor for this question" width="240" /></a> | <a href="docs/media/screens/waveshare/count-answer-true-count.png"><img src="docs/media/screens/waveshare/count-answer-true-count.png" alt="Waveshare — TC conversion supplies the divisor for this question" width="240" /></a> |

## Wager practice (example ramp arithmetic)

Open **Training → Practice → Bet sizing** between rounds. Choose **Practice now** for one exercise, or turn on **Automatic questions** to practice before deals. Automatic questions start off. You can practice in any teaching mode.

A bet ramp assigns a number of units to each count range. The example uses the table minimum as one unit.

| Truncated TC | Example units | At a $5 minimum, before limits |
| --- | ---: | ---: |
| 0 or lower | 1 | $5 |
| +1 | 2 | $10 |
| +2 | 4 | $20 |
| +3 | 8 | $40 |
| +4 or higher | 12 | $60 |

The trainer caps that amount at the table maximum and available bankroll, then rounds down to a $5 step. If your balance is below the minimum, the reference is **NO BET / REFILL**. The exercise tests arithmetic under a chosen set of limits.

On **CHOOSE PRACTICE WAGER**, add or subtract $5 or $25 and select **Submit**. Choose **Cannot fund minimum** for a no-bet answer. **Show example answer** marks assistance. **Manual play / no score** skips grading for that deal. **Cancel checkpoint** leaves the exercise.

The result keeps your first submission, the target, the count range and any limits applied. **Blue plays your chosen wager**, even after a mistake. With a no-bet answer, Blue takes the refill option. Grey opens choices to play or refill, edit the wager, try another question, return to practice or inspect the reference. The offer expires if the relevant balance, rules or shoe change.

Under **Training → Progress → Bet sizing**, **Accuracy** separates the five count ranges and refills. **History** records the original answers. To edit an example between rounds, open **Bet sizing → Bet ramp** and cycle each row through 1, 2, 4, 8 or 12 units. Earlier attempts keep their original targets.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Choose a practice wager before submitting | <a href="docs/media/screens/wager-answer.png"><img src="docs/media/screens/wager-answer.png" alt="StickS3 — Choose a practice wager before submitting" width="240" /></a> | <a href="docs/media/screens/waveshare/wager-answer.png"><img src="docs/media/screens/waveshare/wager-answer.png" alt="Waveshare — Choose a practice wager before submitting" width="240" /></a> |
| Showing the example answer counts as help | <a href="docs/media/screens/wager-help.png"><img src="docs/media/screens/wager-help.png" alt="StickS3 — Showing the example answer counts as help" width="240" /></a> | <a href="docs/media/screens/waveshare/wager-help.png"><img src="docs/media/screens/waveshare/wager-help.png" alt="Waveshare — Showing the example answer counts as help" width="240" /></a> |
| The original submitted wager remains recorded | <a href="docs/media/screens/wager-result-mistake.png"><img src="docs/media/screens/wager-result-mistake.png" alt="StickS3 — The original submitted wager remains recorded" width="240" /></a> | <a href="docs/media/screens/waveshare/wager-result-mistake.png"><img src="docs/media/screens/waveshare/wager-result-mistake.png" alt="Waveshare — The original submitted wager remains recorded" width="240" /></a> |
| Deal with the amount you chose | <a href="docs/media/screens/wager-played-choice.png"><img src="docs/media/screens/wager-played-choice.png" alt="StickS3 — Deal with the amount you chose" width="240" /></a> | <a href="docs/media/screens/waveshare/wager-played-choice.png"><img src="docs/media/screens/waveshare/wager-played-choice.png" alt="Waveshare — Deal with the amount you chose" width="240" /></a> |

## Deviation drills (focused synthetic decisions)

Open **Training → Practice → Deviations** to practice situations where a count can change the recommended move. The drills generate their own hands without advancing your shoe. They use the Hi-Lo indices even if you play the live table with Basic or training Off.

| Entry | What it does |
| --- | --- |
| Practice now | Start a new question. |
| Target | Pick one of 31 indices or mix targets. |
| Mix | Choose Mixed, Below, At or Above the boundary. |
| Rules | Choose a practice profile independently of the table. |
| Replay last mistake | Repeat a retained unassisted mistake and keep its original grade. |
| Policy | Read the counting conventions and rule assumptions. |
| Back | Return to Practice. |

The question shows the cards, dealer upcard, rules and given RC and TC. Tap Grey to move through the legal actions, **Original rules / count**, **Show reference (assisted)** and **Cancel question**. Tap Blue to select.

The three context pages show the fixed rules, count and divisor, funding and question origin. They are part of the question. Opening the reference before you answer counts as help. It compares Basic and Hi-Lo, explains which side of the threshold applies and gives the fallback when a move is unavailable. Unsupported combinations of rules and targets are marked unavailable.

The result shows your answer, the recommended move, threshold and count. Grey starts a new question. Blue returns to the drill menu. Under **Training → Progress → Deviations**, **Accuracy** separates first attempts and replays by target. **History** keeps six pages per attempt covering the result, threshold, fallback, rules, count and funding. See the [original drill guide](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/deviation-drills.md).

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Choose a legal move for the synthetic situation | <a href="docs/media/screens/deviation-question.png"><img src="docs/media/screens/deviation-question.png" alt="StickS3 — Choose a legal move for the synthetic situation" width="240" /></a> | <a href="docs/media/screens/waveshare/deviation-question.png"><img src="docs/media/screens/waveshare/deviation-question.png" alt="Waveshare — Choose a legal move for the synthetic situation" width="240" /></a> |
| Check the rules for this drill | <a href="docs/media/screens/deviation-context-00.png"><img src="docs/media/screens/deviation-context-00.png" alt="StickS3 — Check the rules for this drill" width="240" /></a> | <a href="docs/media/screens/waveshare/deviation-context-00.png"><img src="docs/media/screens/waveshare/deviation-context-00.png" alt="Waveshare — Check the rules for this drill" width="240" /></a> |
| Review the submitted choice and recommendation | <a href="docs/media/screens/deviation-result.png"><img src="docs/media/screens/deviation-result.png" alt="StickS3 — Review the submitted choice and recommendation" width="240" /></a> | <a href="docs/media/screens/waveshare/deviation-result.png"><img src="docs/media/screens/waveshare/deviation-result.png" alt="Waveshare — Review the submitted choice and recommendation" width="240" /></a> |
| Open the named index explanation | <a href="docs/media/screens/deviation-reference-00.png"><img src="docs/media/screens/deviation-reference-00.png" alt="StickS3 — Open the named index explanation" width="240" /></a> | <a href="docs/media/screens/waveshare/deviation-reference-00.png"><img src="docs/media/screens/waveshare/deviation-reference-00.png" alt="Waveshare — Open the named index explanation" width="240" /></a> |

<details>
<summary>See a missed question and the separate replay totals</summary>

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Replay the last unassisted mistake | <a href="docs/media/screens/deviation-replay.png"><img src="docs/media/screens/deviation-replay.png" alt="StickS3 — Replay the last unassisted mistake" width="240" /></a> | <a href="docs/media/screens/waveshare/deviation-replay.png"><img src="docs/media/screens/waveshare/deviation-replay.png" alt="Waveshare — Replay the last unassisted mistake" width="240" /></a> |
| Replay totals stay separate from original attempts | <a href="docs/media/screens/deviation-replay-stats.png"><img src="docs/media/screens/deviation-replay-stats.png" alt="StickS3 — Replay totals stay separate from original attempts" width="240" /></a> | <a href="docs/media/screens/waveshare/deviation-replay-stats.png"><img src="docs/media/screens/waveshare/deviation-replay-stats.png" alt="Waveshare — Replay totals stay separate from original attempts" width="240" /></a> |

</details>

## Action EV and EV review

Once the cards are visible at a player or insurance decision, open **Training → Advice & EV → Action EV**. Grey moves through legal actions and Blue returns. Opening the screen counts as assistance. **EV review** shows estimates captured with earlier decisions. Tap Grey to move through the records.

**Expected value (EV)** estimates the average net return for one action in units of your original wager. At $5, a value of −0.10 units means an estimated average net of −$0.50. A single hand can have a different result. Within this model, the highest value is best even when all choices are negative.

The **infinite-deck replacement** model uses a fixed distribution of cards. It has no access to the dealer’s hidden card or future draws. Hi-Lo can recommend a different move because its rules use the exposed count. Some split estimates are partial or unavailable, especially when funds are limited. Those labels matter when comparing actions.

The trainer records eligible estimates in the background. Recording an estimate alone has no effect on your grade.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Live Action EV labels the replacement model | <a href="docs/media/screens/action-ev-00.png"><img src="docs/media/screens/action-ev-00.png" alt="StickS3 — Live Action EV labels the replacement model" width="240" /></a> | <a href="docs/media/screens/waveshare/action-ev-00.png"><img src="docs/media/screens/waveshare/action-ev-00.png" alt="Waveshare — Live Action EV labels the replacement model" width="240" /></a> |
| EV review keeps the original snapshot and choice | <a href="docs/media/screens/ev-review.png"><img src="docs/media/screens/ev-review.png" alt="StickS3 — EV review keeps the original snapshot and choice" width="240" /></a> | <a href="docs/media/screens/waveshare/ev-review.png"><img src="docs/media/screens/waveshare/ev-review.png" alt="Waveshare — EV review keeps the original snapshot and choice" width="240" /></a> |

## Table setup, shoe and manual money controls

### Manual wagers and virtual funding

Choose **Bet** between rounds. The four shortcuts use 1, 2, 5 or 20 times the table minimum, capped at the maximum. On the default table that gives $5, $10, $25 and $100. **Custom wager** adds or subtracts one or five minimum units. Select **Accept amount** to use it. The wager must fit the limits and available chips.

After a single hand, Grey opens the wager list. After a split, Grey reviews each hand. Blue deals with the chosen amount once any pending Coach review is complete. **BET** includes a double. A split shows the combined **ROUND** total alongside the individual result. An insured single hand shows **NET** and the insurance contribution under **INS**.

Split draws stay visible for at least 0.9 seconds in Fast or 1.2 seconds in Normal. Guide allows two seconds at either speed.

**Session → Bankroll** offers deposits of **$1,000**, **$10,000** or **$100,000** between rounds. If you run out of chips, the refill option adds $1,000. Deposits increase the balance without changing the net from play.

Two separate actions are available between rounds. Each asks you to confirm and starts on **Cancel**.

- **Session → New session** starts with $1,000 and a fresh shoe. It clears session reports and keeps the table, seats, preferences and training scores.
- **Training → Progress → Reset training stats** clears hand, count, wager and drill scores and their histories. It keeps your bankroll, table, preferences and session reports.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Choose a manual wager between rounds | <a href="docs/media/screens/wager.png"><img src="docs/media/screens/wager.png" alt="StickS3 — Choose a manual wager between rounds" width="240" /></a> | <a href="docs/media/screens/waveshare/wager.png"><img src="docs/media/screens/waveshare/wager.png" alt="Waveshare — Choose a manual wager between rounds" width="240" /></a> |
| Custom wager edits the amount before accepting | <a href="docs/media/screens/amount-edited.png"><img src="docs/media/screens/amount-edited.png" alt="StickS3 — Custom wager edits the amount before accepting" width="240" /></a> | <a href="docs/media/screens/waveshare/amount-edited.png"><img src="docs/media/screens/waveshare/amount-edited.png" alt="Waveshare — Custom wager edits the amount before accepting" width="240" /></a> |

<details>
<summary>See funding and session screens</summary>

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Add virtual chips when needed | <a href="docs/media/screens/refill.png"><img src="docs/media/screens/refill.png" alt="StickS3 — Add virtual chips when needed" width="240" /></a> | <a href="docs/media/screens/waveshare/refill.png"><img src="docs/media/screens/waveshare/refill.png" alt="Waveshare — Add $1000 selected in the Bankroll menu" width="240" /></a> |
| Session overview and new session confirmation | <a href="docs/media/screens/summary.png"><img src="docs/media/screens/summary.png" alt="StickS3 — Session overview with the opening balance" width="240" /></a> | <a href="docs/media/menus/round/new-session-confirm.png"><img src="docs/media/menus/round/new-session-confirm.png" alt="Waveshare — Confirm a new session" width="240" /></a> |

</details>

### Table profile and rules

Between rounds, open **Table → Table setup**. Choose a preset, edit the limits in $5 steps and set the dealer cut depth. Select **Apply profile** when you are ready to use the changes.

| Preset | Rules |
| --- | --- |
| H17 / DAS / LS / 3:2 | Default. Dealer hits soft 17. Doubling after a split and late surrender are allowed. Blackjack pays 3:2. |
| S17 / DAS / LS / 3:2 | Dealer stands on soft 17. |
| H17 / DAS / no surrender | Surrender is unavailable. |
| H17 / no DAS / LS / 3:2 | Doubling after a split is unavailable. |
| H17 / DAS / LS / 6:5 | Natural blackjack pays 6:5. |
| Six-deck high limit / H17 | $100 minimum, $10,000 maximum, 3:2 blackjack, DAS, late surrender and a 75% marker. |
| Six-deck high limit / S17 | The same high limits with the dealer standing on soft 17. |

The first five choices preserve your deck count, limits and marker. The two [high-limit examples](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/table-and-bankroll.md#private-and-high-limit-tables) set those values for you. Your balance stays the same.

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/reference/high-limit-profile-sticks3.png"><img src="docs/media/reference/high-limit-profile-sticks3.png" alt="StickS3 — Six decks with $100 to $10,000 limits" width="240"></a> | <a href="docs/media/reference/high-limit-profile-waveshare.png"><img src="docs/media/reference/high-limit-profile-waveshare.png" alt="Waveshare — Six decks with $100 to $10,000 limits" width="240"></a> |

On the opening **Cut the Shoe** screen, hold Blue, tap Grey to cycle through **1**, **6** and **8** decks, then press Blue to confirm. You return to the cut. The original [chart gallery](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/full-strategy-charts.md) covers the rules and deck combinations.

The presets use a US hole card and dealer peek. You can double on any first two cards and split up to four hands, subject to the selected rules and available chips. Split aces get one card each and cannot be split again. European no-hole-card play, early surrender and additional side bets are outside these [table rules](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/TABLE_RULES.md).

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Edit the pending table profile | <a href="docs/media/screens/profile.png"><img src="docs/media/screens/profile.png" alt="StickS3 — Edit the pending table profile" width="240" /></a> | <a href="docs/media/screens/waveshare/profile.png"><img src="docs/media/screens/waveshare/profile.png" alt="Waveshare — Edit the pending table profile" width="240" /></a> |
| Choose one of the supported generic presets | <a href="docs/media/screens/profile-preset.png"><img src="docs/media/screens/profile-preset.png" alt="StickS3 — Choose one of the supported generic presets" width="240" /></a> | <a href="docs/media/screens/waveshare/profile-preset.png"><img src="docs/media/screens/waveshare/profile-preset.png" alt="Waveshare — Choose one of the supported generic presets" width="240" /></a> |

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/screens/rules-00.png"><img src="docs/media/screens/rules-00.png" alt="StickS3 — Table rules displays the active conditions rather than silently assuming a casino preset" width="240" /></a> | <a href="docs/media/screens/waveshare/rules-00.png"><img src="docs/media/screens/waveshare/rules-00.png" alt="Waveshare — Table rules displays the active conditions rather than silently assuming a casino preset" width="240" /></a> |

*Open Table → Current rules to check the active profile.*

### Player cut, dealer marker and shoe information

The **player cut** rotates the shuffled stack. A six- or eight-deck shoe leaves at least 52 cards on either side. A one-deck game leaves at least 10.

The **dealer marker** tells the game when to shuffle after the current round. It starts at 75% for six or eight decks. One-deck play is solo and caps the marker at 20 of 52 cards to leave a reserve for the last round. You can still track both counts while Guide uses the single-deck Basic chart.

After the cut and one unseen burn, **SHOE IS READY** appears. **Table → Shoe info** shows the shoe number, cards remaining, held and discarded cards, marker and shuffle status. Opening it can affect assistance for count questions and live decisions.

If a round exhausts the shoe, the trainer shuffles the discards, keeps all cards in play out of that shuffle, burns one unseen card and starts the count again. A full shuffle follows the round. See the [shoe procedure](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/extra-seats-engine.md).

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Moving the player cut changes its position | <a href="docs/media/screens/cut-moved.png"><img src="docs/media/screens/cut-moved.png" alt="StickS3 — Moving the player cut changes its position" width="240" /></a> | <a href="docs/media/screens/waveshare/cut-moved.png"><img src="docs/media/screens/waveshare/cut-moved.png" alt="Waveshare — Moving the player cut changes its position" width="240" /></a> |
| Dealer marker depth is a separate setting | <a href="docs/media/screens/profile-depth.png"><img src="docs/media/screens/profile-depth.png" alt="StickS3 — Dealer marker depth is a separate setting" width="240" /></a> | <a href="docs/media/screens/waveshare/profile-depth.png"><img src="docs/media/screens/waveshare/profile-depth.png" alt="Waveshare — Dealer marker depth is a separate setting" width="240" /></a> |

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/screens/shoe-info.png"><img src="docs/media/screens/shoe-info.png" alt="StickS3 — Shoe information reveals depth and shuffle information and therefore counts as an aid" width="240" /></a> | <a href="docs/media/screens/waveshare/shoe-info.png"><img src="docs/media/screens/waveshare/shoe-info.png" alt="Waveshare — Shoe information reveals depth and shuffle information and therefore counts as an aid" width="240" /></a> |

*Shoe information reveals depth while keeping hidden faces out of view.*

### Optional tablemates and card reviews

With six or eight decks, open **Table → Table setup → Other seats / your place**. Choose up to six other players and your place in the deal order. Select **Apply seating / fresh shoe** between rounds. The other seats use Basic strategy, wager the minimum and keep their own chips. Choose zero for solo play.

Watch each seat’s first cards and later draws before your turn. The display names the seat and hand. **Review table cards** steps through exposed hands, including splits and visible dealer cards. In solo play, **Review cards** groups the player and dealer cards four per page. Grey advances and Blue returns. Hidden cards stay hidden.

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/tablemates.gif"><img src="docs/media/tablemates.gif" alt="StickS3 — Other seats and their exposed cards are presented by the actual game" width="240" /></a> | <a href="docs/media/screens/waveshare/tablemates.gif"><img src="docs/media/screens/waveshare/tablemates.gif" alt="Waveshare — Other seats and their exposed cards are presented by the actual game" width="240" /></a> |

*Watch the other hands in order to keep the running count.*

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Choose the number of seats and your place | <a href="docs/media/screens/table-seats.png"><img src="docs/media/screens/table-seats.png" alt="StickS3 — Choose the number of seats and your place" width="240" /></a> | <a href="docs/media/screens/waveshare/table-seats.png"><img src="docs/media/screens/waveshare/table-seats.png" alt="Waveshare — Choose the number of seats and your place" width="240" /></a> |
| Review exposed hands across the table | <a href="docs/media/screens/seat-cards.png"><img src="docs/media/screens/seat-cards.png" alt="StickS3 — Review exposed hands across the table" width="240" /></a> | <a href="docs/media/screens/waveshare/seat-cards.png"><img src="docs/media/screens/waveshare/seat-cards.png" alt="Waveshare — Review exposed hands across the table" width="240" /></a> |

## Session totals and analysis

**Session → Overview** shows your bankroll, completed rounds and net. Grey turns the page for more totals. **Bankroll → Balance details** shows chips, deposits, cashouts and net, followed by outcomes and stakes. The three deposit options add virtual chips separately from play.

**Session → Reports** opens analysis of your settled rounds and first answers. Grey moves through pages, categories or earlier records. Blue returns to the reports menu.

| Report | What you can check |
| --- | --- |
| Session statistics | Money and stakes, wins, losses, pushes, best and worst rounds, average, sample standard deviation, streaks and a reference interval. |
| Net history | How your cumulative net changed over time, excluding deposits and cashouts. |
| Round records | The starting wager, total at stake, return, net and balance. Stakes include doubles, splits and insurance. |
| Decision accuracy | Live decisions for hard hands, soft hands, pairs and insurance, plus separate wager categories. Drills have their own scores. |
| Decision EV | Estimated cost for eligible **Basic** decisions. Independent and assisted samples appear separately, with reasons for any omissions. |
| Decision history | Your first move, recommendation, strategy, count, help and available EV comparison. |
| About these reports | How the game counts money, grades choices and measures variation. |
| Back | Return to Session. |

The most recent 128 rounds and 128 first answers remain available for inspection. Totals continue beyond those histories. Starting a new session clears the reports and keeps training scores. The other players’ balances never enter your net. Negative net and mean values appear in red, positive values in green and zero in gold.

After **30 settled rounds**, the statistics include a normal reference band. It describes the observed variation. Rounds from the same shoe can depend on one another, and bet sizes can change, so the band cannot establish an advantage or forecast the chance of running out of chips.

Decision EV excludes Hi-Lo choices because an index can legitimately disagree with the replacement model. Partial and missing estimates stay out of the comparison. A balance discrepancy or the one-million-round recording limit stops further capture and marks the report partial. See the [analysis definitions](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/SESSION_ANALYSIS.md).

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Open Reports from the Session menu | <a href="docs/media/screens/session.png"><img src="docs/media/screens/session.png" alt="StickS3 — Open Reports from the Session menu" width="240" /></a> | <a href="docs/media/screens/waveshare/session.png"><img src="docs/media/screens/waveshare/session.png" alt="Waveshare — Open Reports from the Session menu" width="240" /></a> |
| Funding and gambling net remain distinct | <a href="docs/media/screens/bankroll-00.png"><img src="docs/media/screens/bankroll-00.png" alt="StickS3 — Funding and gambling net remain distinct" width="240" /></a> | <a href="docs/media/screens/waveshare/bankroll-00.png"><img src="docs/media/screens/waveshare/bankroll-00.png" alt="Waveshare — Funding and gambling net remain distinct" width="240" /></a> |
| Inspect settled session totals | <a href="docs/media/screens/analysis-summary-00.png"><img src="docs/media/screens/analysis-summary-00.png" alt="StickS3 — Inspect settled session totals" width="240" /></a> | <a href="docs/media/screens/waveshare/analysis-summary-00.png"><img src="docs/media/screens/waveshare/analysis-summary-00.png" alt="Waveshare — Inspect settled session totals" width="240" /></a> |
| View cumulative settled net | <a href="docs/media/screens/analysis-graph-00.png"><img src="docs/media/screens/analysis-graph-00.png" alt="StickS3 — View cumulative settled net" width="240" /></a> | <a href="docs/media/screens/waveshare/analysis-graph-00.png"><img src="docs/media/screens/waveshare/analysis-graph-00.png" alt="Waveshare — View cumulative settled net" width="240" /></a> |
| Session first-answer accuracy has its own pages | <a href="docs/media/screens/analysis-accuracy-00.png"><img src="docs/media/screens/analysis-accuracy-00.png" alt="StickS3 — Session first-answer accuracy has its own pages" width="240" /></a> | <a href="docs/media/screens/waveshare/analysis-accuracy-00.png"><img src="docs/media/screens/waveshare/analysis-accuracy-00.png" alt="Waveshare — Session first-answer accuracy has its own pages" width="240" /></a> |
| Hi-Lo choices are excluded from Basic model comparisons | <a href="docs/media/screens/analysis-costs-hilo-unavailable.png"><img src="docs/media/screens/analysis-costs-hilo-unavailable.png" alt="StickS3 — Hi-Lo choices are excluded from Basic model comparisons" width="240" /></a> | <a href="docs/media/screens/waveshare/analysis-costs-hilo-unavailable.png"><img src="docs/media/screens/waveshare/analysis-costs-hilo-unavailable.png" alt="Waveshare — Hi-Lo choices are excluded from Basic model comparisons" width="240" /></a> |

<details>
<summary>See the retained round and decision records</summary>

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Review individual settled rounds | <a href="docs/media/screens/analysis-rounds-00.png"><img src="docs/media/screens/analysis-rounds-00.png" alt="StickS3 — Review individual settled rounds" width="240" /></a> | <a href="docs/media/screens/waveshare/analysis-rounds-00.png"><img src="docs/media/screens/waveshare/analysis-rounds-00.png" alt="Waveshare — Review individual settled rounds" width="240" /></a> |
| Review the first choice for each decision | <a href="docs/media/screens/analysis-decisions-00.png"><img src="docs/media/screens/analysis-decisions-00.png" alt="StickS3 — Review the first choice for each decision" width="240" /></a> | <a href="docs/media/screens/waveshare/analysis-decisions-00.png"><img src="docs/media/screens/waveshare/analysis-decisions-00.png" alt="Waveshare — Review the first choice for each decision" width="240" /></a> |

</details>

### Expected results

Open **Charts & guide → Expected results** for a **100-round example starting with $1,000**. Gold traces the average balance, blue dashes mark the median and shaded bands show how far the simulated sessions spread out. These recorded examples have their own bankrolls.

While browsing, Grey advances to the next graph. Blue opens **Suggested setups**. Try 100, 1,000 or 10,000 rounds with $1,000, compare starting balances of $1,000 and $10,000, or design your own simulation. **Back** returns to the graph you were viewing.

**Useful info → Bankroll & risk** opens a [six-page lesson](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/bankroll-risk.md) on average, median and risk. Grey advances through the lesson and Blue opens setup. The long example shows how a **$2.50 median finish** can coexist with a **$4,195.33 average finish** after up to 100,000 rounds. Both figures include the starting balance.

Hold Blue on the opening graph for more options.

- **Understand results** shows the study’s numbers, assumptions and limits.
- **Compare & simulate** lets you compare plans and browse 675 recorded examples.
- **Explore graph** lets you zoom, change the scale, select outcome bands and inspect saved rounds. In **POINTS** or **YOUR RUN**, Grey moves to the next stored round and Blue to the previous one.

Use **Edit your simulation** to set the number of rounds, starting balance, bets, rules, session count and random seed. You can edit these settings while keeping the current results. **Run simulation** starts a new set of sessions. You can pause, resume, update the graph or stop and keep the completed results. If a run is active when you open a recorded example, the trainer asks whether to keep it.

The [paired bankroll graphs](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/bankroll-comparison.md) show gain or loss. Ordinary examples and the lesson show ending balances. The [original simulation guide](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/long-run-ev-guide.md) explains the controls and assumptions.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| 100 rounds starting at $1,000 | <a href="docs/media/reference/suggested-opening-sticks3.png"><img src="docs/media/reference/suggested-opening-sticks3.png" alt="StickS3 100-round example with next graph and Setup controls" width="320" /></a> | <a href="docs/media/reference/suggested-opening-waveshare.png"><img src="docs/media/reference/suggested-opening-waveshare.png" alt="Waveshare 100-round example with next graph and Setup controls" width="320" /></a> |
| Suggested setups | <a href="docs/media/reference/suggested-setups-sticks3.png"><img src="docs/media/reference/suggested-setups-sticks3.png" alt="StickS3 suggested session lengths and bankroll comparison" width="320" /></a> | <a href="docs/media/reference/suggested-setups-waveshare.png"><img src="docs/media/reference/suggested-setups-waveshare.png" alt="Waveshare suggested session lengths and bankroll comparison" width="320" /></a> |

## Settings (sound, display and speed)

The StickS3 Settings menu contains **Display**, **Sound**, **Speed** and **Back**. To add chips, open **Session → Bankroll**. To adjust the count display, open **Training → Live counts**.

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/menus/stick/settings.png"><img src="docs/media/menus/stick/settings.png" alt="StickS3 — Settings groups Display, Sound and Speed before the less frequently changed options" width="240" /></a> | <a href="docs/media/menus/round/settings.png"><img src="docs/media/menus/round/settings.png" alt="Waveshare — Settings groups Display, Sound and Speed before the less frequently changed options" width="240" /></a> |

*The Blood port keeps settings in memory until restart.*

### Sound

Open **Settings → Sound**. Turning off **Master sound** mutes playback and tests while keeping your volume and category choices. **Volume** starts at 20%. Setting it to zero silences all sounds.

**Categories** has three switches. **Menus** controls navigation and manual chip sounds. **Cards** covers deals, flips and shuffles. **Results** covers outcomes and awards.

In **Volume**, Grey lowers the level and Blue raises it. Each step is one percentage point from 0% through 10%, then five points up to 100%. Hold Blue to audition a deal or Grey to return to play. **Test sounds** offers Deal, Win and Menu. These samples work even if their category is off and still respect master mute and zero volume.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Master sound and category settings | <a href="docs/media/menus/stick/sound.png"><img src="docs/media/menus/stick/sound.png" alt="StickS3 — Master sound and category settings" width="240" /></a> | <a href="docs/media/menus/round/sound.png"><img src="docs/media/menus/round/sound.png" alt="Waveshare — Master sound and category settings" width="240" /></a> |
| Adjust the volume in smaller steps below 10% | <a href="docs/media/screens/audio-volume.png"><img src="docs/media/screens/audio-volume.png" alt="StickS3 — Adjust the volume in smaller steps below 10%" width="240" /></a> | <a href="docs/media/screens/waveshare/audio-volume.png"><img src="docs/media/screens/waveshare/audio-volume.png" alt="Waveshare — Adjust the volume in smaller steps below 10%" width="240" /></a> |

| M5Stack StickS3 | Waveshare 1.75C |
| :---: | :---: |
| <a href="docs/media/menus/stick/test-sounds.png"><img src="docs/media/menus/stick/test-sounds.png" alt="StickS3 — Named deal, win and menu tests are available without changing training mode" width="240" /></a> | <a href="docs/media/menus/round/test-sounds.png"><img src="docs/media/menus/round/test-sounds.png" alt="Waveshare — Named deal, win and menu tests are available without changing training mode" width="240" /></a> |

*Try each sound without changing the training mode or revealing an answer.*

### Display

Open **Settings → Display → Colors** to see the felt and card back together. Grey moves between **Background**, **Card back** and **Back**. Blue cycles the highlighted choice. Changes appear immediately and last until restart. The red menu theme stays the same when you change the table.

**Table backgrounds**

| Device | Black | Blue | Green | Red |
| --- | :---: | :---: | :---: | :---: |
| StickS3 | <a href="docs/media/colors/stick-background-black.png"><img src="docs/media/colors/stick-background-black.png" alt="StickS3 Black background preview" width="132" /></a> | <a href="docs/media/colors/stick-background-blue.png"><img src="docs/media/colors/stick-background-blue.png" alt="StickS3 Blue background preview" width="132" /></a> | <a href="docs/media/colors/stick-background-green.png"><img src="docs/media/colors/stick-background-green.png" alt="StickS3 Green background preview" width="132" /></a> | <a href="docs/media/colors/stick-background-red.png"><img src="docs/media/colors/stick-background-red.png" alt="StickS3 Red background preview" width="132" /></a> |
| Waveshare 1.75C | <a href="docs/media/colors/waveshare-background-black.png"><img src="docs/media/colors/waveshare-background-black.png" alt="Waveshare Black background preview" width="132" /></a> | <a href="docs/media/colors/waveshare-background-blue.png"><img src="docs/media/colors/waveshare-background-blue.png" alt="Waveshare Blue background preview" width="132" /></a> | <a href="docs/media/colors/waveshare-background-green.png"><img src="docs/media/colors/waveshare-background-green.png" alt="Waveshare Green background preview" width="132" /></a> | <a href="docs/media/colors/waveshare-background-red.png"><img src="docs/media/colors/waveshare-background-red.png" alt="Waveshare Red background preview" width="132" /></a> |

**Card backs**

| Device | Gold | Red | Blue | Charcoal |
| --- | :---: | :---: | :---: | :---: |
| StickS3 | <a href="docs/media/colors/stick-card-back-gold.png"><img src="docs/media/colors/stick-card-back-gold.png" alt="StickS3 Gold card back preview" width="132" /></a> | <a href="docs/media/colors/stick-card-back-red.png"><img src="docs/media/colors/stick-card-back-red.png" alt="StickS3 Red card back preview" width="132" /></a> | <a href="docs/media/colors/stick-card-back-blue.png"><img src="docs/media/colors/stick-card-back-blue.png" alt="StickS3 Blue card back preview" width="132" /></a> | <a href="docs/media/colors/stick-card-back-charcoal.png"><img src="docs/media/colors/stick-card-back-charcoal.png" alt="StickS3 Charcoal card back preview" width="132" /></a> |
| Waveshare 1.75C | <a href="docs/media/colors/waveshare-card-back-gold.png"><img src="docs/media/colors/waveshare-card-back-gold.png" alt="Waveshare Gold card back preview" width="132" /></a> | <a href="docs/media/colors/waveshare-card-back-red.png"><img src="docs/media/colors/waveshare-card-back-red.png" alt="Waveshare Red card back preview" width="132" /></a> | <a href="docs/media/colors/waveshare-card-back-blue.png"><img src="docs/media/colors/waveshare-card-back-blue.png" alt="Waveshare Blue card back preview" width="132" /></a> | <a href="docs/media/colors/waveshare-card-back-charcoal.png"><img src="docs/media/colors/waveshare-card-back-charcoal.png" alt="Waveshare Charcoal card back preview" width="132" /></a> |

In **Brightness**, Grey lowers the level and Blue raises it in steps of about five percentage points, from 8% to 100%. Hold Grey to return to play. **Screen** rotates the display 180°.

### StickS3 startup colors

Blood picks a felt and card back together each time the StickS3 starts. Compared with the original, only the odds of matching red and matching blue have changed.

**75%** for red felt with red card backs.

[![Red felt and red card backs](docs/media/colors/startup-red-on-red.png)](docs/media/colors/startup-red-on-red.png)

**21%** across three pairs, **7% each** for black with charcoal, blue with blue and green with gold.

[![Black with charcoal, blue with blue and green with gold](docs/media/colors/startup-three-featured-pairs.png)](docs/media/colors/startup-three-featured-pairs.png)

**3.6%** across the twelve other standard pairs, **0.3% each**.

[![Twelve other standard felt and card-back combinations](docs/media/colors/startup-other-standard-pairs.png)](docs/media/colors/startup-other-standard-pairs.png)

**0.4%** for a mystery pair.

### Speed

Choose **Fast** or **Normal**. Fast is the default. It shortens delays between cards, dealer actions and other players’ turns. Normal gives you more time to watch each stage. Both show every exposed card, leave quizzes and reviews untimed and use the same button holds. Speed, volume and brightness have no effect on grading.

| Screen | M5Stack StickS3 | Waveshare 1.75C |
| --- | :---: | :---: |
| Fast is the default speed | <a href="docs/media/menus/stick/settings.png"><img src="docs/media/menus/stick/settings.png" alt="StickS3 — Fast is the default speed" width="240" /></a> | <a href="docs/media/menus/round/settings.png"><img src="docs/media/menus/round/settings.png" alt="Waveshare — Fast is the default speed" width="240" /></a> |
| Normal gives you more time between cards | <a href="docs/media/screens/settings-normal-speed.png"><img src="docs/media/screens/settings-normal-speed.png" alt="StickS3 — Normal gives you more time between cards" width="240" /></a> | <a href="docs/media/screens/waveshare/settings-normal-speed.png"><img src="docs/media/screens/waveshare/settings-normal-speed.png" alt="Waveshare — Normal gives you more time between cards" width="240" /></a> |

### Count preferences

**Training → Live counts** lets you change the display for normal play and Guide independently. See the [original settings guide](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/SETTINGS.md) for more about these controls.

## Save and resume

The StickS3 keeps the hand, shoe, settings and training history in memory. Restarting the device begins a fresh game with the default settings. Reloading the offline Blood preview does the same.

To start over **without losing your training scores**, choose **Session → New session** between rounds and leave the device on. The [original browser edition’s saved checkpoints and recovery options](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/RESUME.md) are specific to that edition.

## Three suggested training paths

1. **Learn a strategy.** Between rounds, pick Basic or Hi-Lo under **Training → Strategy**. Switch to Guide and read the rule for each dealer card. Watch how it changes when the hand becomes hard or soft.
2. **Check your own decisions.** Switch to Test and turn off the normal count display. Play without opening Hint or Action EV. In Round review, compare your first choice with the recommendation regardless of whether you won or lost.
3. **Practice counting in stages.** Set Normal speed and keep RC as the cards appear. Try Running count, Decks remaining and True count in order. Use Deviations to practice thresholds and Bet sizing to work through the example ramp. Check assisted and independent scores separately.

## Trainer glossary

| Term | Meaning in the trainer |
| --- | --- |
| RC / TC | Running count of exposed cards and true count per undealt deck. |
| Index / deviation | A count threshold and the change from Basic strategy it can trigger. |
| Truncate toward zero | Drop the fractional part. For example, −2.8 becomes −2. |
| Policy | The Basic or Hi-Lo rules used to recommend and grade a move. |
| Count display | Optional RC or RC + TC on the table, independent of strategy. |
| Checkpoint / token | The fixed position for a question and the identifier for one attempt. Reopening a position preserves relevant help and first answers. |
| Assisted | An attempt where you saw relevant help. The trainer tracks it separately from independent accuracy. |
| First answer | Your original accepted choice, kept through corrections and replays. |
| EV / unit | Estimated net per original wager. In bet practice, one unit is the table minimum. |
| Replacement model | A calculation that uses the same card distribution for every draw. |
| SD / drawdown | Standard deviation measures how widely results vary. Drawdown measures a fall from a previous net peak. |
| Session / restart | A new session resets the table balance and reports. A restart also clears training history and settings. |

The original [screen guide](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/SCREEN_GUIDE.md) includes more examples. For the underlying rules and calculations, see [strategy sources](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/strategy-sources.md), [count conventions](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/count-reference.md), [table conditions](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/TABLE_RULES.md) and [session analysis](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/SESSION_ANALYSIS.md).

## Rules and model scope

The default table uses **six decks, H17, DAS, late surrender, 3:2 blackjack, $5–$500 limits and a 75% marker**. The [table rules](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/TABLE_RULES.md) describe generic practice profiles. [Table choices and bankroll](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/table-and-bankroll.md) explains the one-deck reserve, hand and round results, and the difference between a buy-in and a simulation bankroll.

Play uses a finite shoe. Basic and BJA2018 Hi-Lo advice use exposed information. [Action EV](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/SESSION_ANALYSIS.md) uses an infinite-deck replacement model, so it cannot tell you the exact value of a move in the remaining shoe. The [count policy](https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/count-reference.md) and example bet ramp are teaching tools. This virtual-chip trainer makes no promise of a casino advantage.

## Build and validation

The [Blood source](src) implements blackjack, Hi-Lo, coaching, reports, simulations and screen drawing. C connects the game to the display, buttons, sound and memory. A small assembly routine starts the chip. [Implementation notes](docs/Implementation.md) describe the native build and the link checks. The original Rust comparison programs stay outside the release.

Use the [toolchain guide](docs/Toolchain.md) and an authorized copy of the pinned v0.12.24 source archive to prepare the graphics and sound banks. Run the following commands from the repository root after setup.

```bash
bash build.sh
python3 -B tools/check_link.py
bash waveshare/build.sh
python3 -B tools/check_link.py --waveshare
python3 -B waveshare/test/run.py
blood --db "$BUILD/db" test --release
python3 -B test/board/run.py
"$BLOOD_ESP_TOOLS/env/bin/python" -B test/install.py
```

The [offline StickS3 installer](docs/Install.md#app-only-installation-on-a-paired-sticks3) requires the stock v0.12.24 layout and checks a private rollback before writing. The image updates the app only. Use the [Waveshare instructions](docs/Waveshare.md) for the round board. The two images require different hardware and flash layouts.

### Play in your browser

[Open Blackjack Trainer in Blood](https://xberenguer.github.io/blackjack-trainer-blood/) on your phone or computer. The player loads the original files from the pinned GitHub revision and verifies them before starting. Press Blue twice to deal. Use Grey to hit or Blue to stand. Hold Grey for the menu. Restart clears your session.

For an offline copy, complete the [host build](docs/Toolchain.md) and run the preview generator.

```bash
python3 -B tools/preview.py "$BUILD"
```

Open `Play Blood.html` in the build directory. Press **G** or **←** for Grey and **B** or **→** for Blue. You can also use the on-screen buttons. Press Blue twice to start. The preview runs offline and resets when the page reloads.

## Releases and verification

The [release notes](CHANGELOG.md) describe what changed in Blood. The [engine results](docs/Engine.md) cover 17,780 simulated rounds. The [validation report](docs/Validation.md) separates the host comparisons from tests on each physical board. On the [physical Waveshare](docs/Validation.md#physical-waveshare), 751 sampled states and 169 full screens matched, including a 100-round run. Those device results were recorded on earlier builds. Version 1.0.3 passed host tests and simulated installations. Its browser flashing path awaits physical qualification. The [build lock](release.lock.json) identifies both images by hash.

[Coverage and limits](docs/Coverage.md) explain the differences that matter when comparing the builds. The animations in this guide use synthetic deals at the original display intervals. They show the order of play and do not measure hardware speed.

## Project and publication notes

Thanks to [xberenguer](https://github.com/xberenguer/blackjack-trainer) for Blackjack Trainer, the training material, the screen layouts and the illustrated guide adapted here. This independent port uses [Blood](https://github.com/anomalyco/blood). It has no affiliation with a casino or VideoPoker.com.

The [credits and notices](NOTICE.md) cover the original project, inherited artwork, fonts and sounds. Review the rights for visible third-party material before publishing illustrations. The source tree excludes firmware, raw game asset banks, player data, USB identities and private backups. [Firmware releases](https://github.com/xberenguer/blackjack-trainer-blood/releases) include the embedded game data and notices. See [automated builds and releases](docs/Releasing.md).
