# Board logic tests

Run from the project root with Python 3 and a C11 host compiler.

```sh
python3 -B test/board/run.py
python3 -B test/board/run.py --sanitize
```

The second command requires AddressSanitizer and UndefinedBehaviorSanitizer.
The compiler defaults to `cc`. Set `CC=gcc` or `CC=clang` to choose one.
On Linux each command should print three PASS lines and exit successfully.

The runner compiles temporary copies of the relevant firmware functions in a
temporary directory and removes them on exit. It uses no device, serial port,
firmware image, commercial assets, game engine, downloads or Xtensa SDK.

- `controls.c` feeds key samples and command bytes into the actual debounce,
  release, seed and input routines. A stub controller advances a simulated
  split hand. The cases include both keys, other seats, both transition
  types, a release or hold recognized on the transition poll, subsequent taps,
  the count chord, invalid seed messages and a mute request during a partial
  command. A simulated backlight register checks all 256 input levels. The
  firmware first rounds down to a whole percent, with a 1% minimum, then
  converts to the 10-bit duty cycle.
- `audio.c` checks the clock divider, pin selection and stereo packing with
  synthetic lengths for all 14 cue numbers. One numeric sentinel and otherwise
  empty buffers stay in memory. It checks queue order, category filtering,
  auditions, interruption, descriptor ownership, recovery from a failed
  power-controller transaction, stalled transfers and DMA faults. It checks
  that unread samples survive successful recovery and output stays silent
  after a failed restart. No sound is played.
- The stream test checks 16 consecutive cues without a DMA restart and a
  simulated 104 ms draw with two refills. The queue stays at eight 256-frame
  pages, about 93 ms at 22,050 frames per second. During rendering, image
  and text drawing functions replenish returned pages. The board defers
  amplifier changes, fault recovery and new cue dispatch to normal servicing.
  Another 3,000 simulated transfers vary the number of released pages, checking
  ownership, cue accounting, uninterrupted output and the mute latch.
- A separate reference reader checks 56 clip endings across 14 synthetic
  lengths and one to four pages returned per service call. The first silent
  frame ends the clip. If a clip fills the last available page exactly,
  the next cue waits until at least one more frame can be written.

## Browser control timing

After building the browser game, run the following optional Node.js test.
Pass the build directory containing `trainer.wasm` and `bank.bin`.

```sh
node test/board/preview.cjs "$BUILD"
```

The test runs the preview script with the compiled game and a simulated
clock. It opens no browser and plays no sound. Seed 10 deals a pair on
the first round. At the end of the 900 ms split reveal, the test checks
a release and a hold of each button. A press that started during the
reveal must leave the first hand ready to play. A new Blue press at or
after that boundary must stand on the first hand and activate the second.

## Silent hardware diagnostics

The USB command `q` latches a separate test mute in RAM. It disables the
amplifier and sends zeroes to the output while allowing cue processing and
sample counters to continue. It leaves game sound preferences unchanged.
The test checks that muting survives three in-memory session resets and
suppresses the numeric sentinel even with game sound enabled. A real boot
clears the latch. Hardware test clients should require `test_mute=true`,
`amp_output=true`, `amp_on=false` and bit 3 of `amp_level` clear before
sending gameplay commands.

## Scope

For native compilation the runner adapts descriptor size to the host pointer
width, replaces Xtensa memory barriers with no-ops and models the I²S
configuration latch. It checks the source boundaries before compiling.
These tests cannot establish electrical behavior, physical audio quality,
actual DMA timing, real randomness, or end-to-end play on a StickS3.

On Linux, `psram.c` tests the external memory driver against a simulated register
map and ROM calls. The 19 cases cover both supported clock settings, package
and capacity checks, a busy address space, aliasing, memory faults and failed
initialization. These tests cannot measure timing or signal integrity on a board.
The control tests also check that a study advances only on idle ticks, using
either the full workspace or the fallback path.

The preview test also runs a complete 128-session study with the actual Blood
controller. It checks the first published sample group, pause, resume and
completion, then verifies that a fresh game starts with no published results.
