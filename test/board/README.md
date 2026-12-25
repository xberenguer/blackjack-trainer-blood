# Board logic tests

Run from the project root with Python 3 and a C11 host compiler.

```sh
python3 -B test/board/run.py
python3 -B test/board/run.py --sanitize
```

The second command requires AddressSanitizer and UndefinedBehaviorSanitizer.
The compiler defaults to `cc`. Set `CC=gcc` or `CC=clang` to choose one.
Each command should print two PASS lines and exit successfully.

The runner compiles temporary copies of the relevant firmware functions in a
temporary directory and removes them on exit. It uses no device, serial port,
firmware image, commercial assets, game engine, downloads or Xtensa SDK.

- `controls.c` feeds key samples and command bytes into the actual debounce,
  release, seed and input routines. A stub controller advances a simulated
  split hand. The cases include both keys, other seats, both transition
  types, subsequent taps, holds, the count chord, invalid seed messages
  and a mute request during a partial command.
- `audio.c` checks the clock divider, pin selection and stereo packing with
  synthetic lengths for all 14 cue numbers. One numeric sentinel and otherwise
  empty buffers stay in memory. It checks queue order, category filtering,
  auditions, interruption, descriptor ownership, recovery from a failed
  power-controller transaction and a stalled transfer restart. No sound is
  played.
- The stream test checks 16 consecutive cues without a DMA restart and a
  simulated 104 ms rendering delay. The steady queue of eight 256-frame pages
  corresponds to about 93 ms at 22,050 frames per second. The firmware can
  extend it to eleven pages before rendering and drains back to eight.
  Another 3,000 simulated transfers vary the number of released pages, checking
  ownership, cue accounting, uninterrupted output and the mute latch.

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
