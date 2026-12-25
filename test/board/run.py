#!/usr/bin/env python3
"""Build the isolated board logic tests locally. No firmware toolchain required."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile
import sys


HERE = Path(__file__).resolve().parent
PORT = HERE.parents[1]


def section(path, begin, end):
    source = path.read_text()
    if source.count(begin) != 1 or source.count(end) != 1:
        raise ValueError(f"{path.name} structure changed, review host test boundary")
    start = source.index(begin)
    return source[start:source.index(end, start)]


def prepare(tmp):
    # The button sampler, startup seed selection and serial parser depend
    # only on the fake endpoint variables and app bindings in controls.c.
    platform = section(PORT / "device/platform.c", "struct keys {",
                       "__attribute__((noreturn)) void device_main(")
    bindings = section(PORT / "app.c", "#define S device_state", "void app_presented(")
    brightness = section(PORT / "device/board.c", "void device_brightness(",
                         "void device_flip(")
    (tmp / "controls.inc").write_text(platform + brightness + bindings)

    # Compile the actual driver. Keep all target file modifications confined
    # to this temporary translation unit, and reject unexpected source drift.
    audio = (PORT / "device/audio.c").read_text()
    changes = [
        ('#include "hw.h"', '', 1),
        ('sizeof(struct desc)==12', 'sizeof(struct desc)==3*sizeof(void*)', 1),
        ('__asm__ volatile("memw" ::: "memory");', '(void)0;', 1),
        ('__asm__ volatile ("memw" ::: "memory");', '(void)0;', 1),
        # Hardware clears the update flag when I2S configuration is latched.
        ('if (!(I2S(0x24)&BIT(8)))', 'if (mock_latched())', 1),
    ]
    for before, after, count in changes:
        if audio.count(before) != count:
            raise ValueError(f"review host adapter for {before}")
        audio = audio.replace(before, after)
    (tmp / "audio.inc").write_text(audio)


PSRAM_CASES = (
    "standard", "160", "offset", "wrong-package", "wrong-size", "high-cap",
    "ecc", "ddr", "pre-used", "no-room", "unsupported-clock", "bad-vendor",
    "bad-density", "bad-mr", "map-fail", "alias-mmu", "alias-ram", "stuck", "flip",
)


def prepare_psram(tmp):
    # Use a synthetic address space and ordinary C callbacks for ROM functions.
    source = (PORT / "device/psram.c").read_text()
    rom = {
        "08b8": "cmd", "0894": "pins", "093c": "swap", "18b4": "suspend",
        "19b0": "map", "18c0": "resume", "1734": "stop_autoload",
        "16c8": "writeback", "1740": "autoload", "16b0": "invalidate",
    }
    changes = [
        ('#include "hw.h"', '', 1),
        ('__asm__ volatile("memw; isync" ::: "memory");', '', 2),
    ]
    changes.extend((f"0x4000{a}u", f"(&mock_{name})", 1) for a, name in rom.items())
    for before, after, count in changes:
        if source.count(before) != count:
            raise ValueError(f"Review external memory adapter for {before}")
        source = source.replace(before, after)
    (tmp / "psram.inc").write_text(source)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sanitize", action="store_true", help="enable ASan and UBSan")
    args = parser.parse_args()
    cc = [os.environ.get("CC", "cc"), "-std=c11", "-O1", "-g", "-Wall", "-Werror",
          "-I", str(PORT / "device")]
    if args.sanitize:
        cc.extend(["-fno-omit-frame-pointer", "-fsanitize=address,undefined",
                   "-fno-sanitize-recover=all"])
    with tempfile.TemporaryDirectory(prefix="board-test-") as folder:
        tmp = Path(folder)
        prepare(tmp)
        tests = ["audio", "controls"]
        if sys.platform == "linux":
            prepare_psram(tmp)
            tests.append("psram")
        else:
            print("SKIP simulated PSRAM registers require Linux")
        for name in tests:
            subprocess.run([*cc, "-I", folder, str(HERE / (name + ".c")), "-o", name],
                           cwd=tmp, check=True)
            if name == "psram":
                for case in PSRAM_CASES:
                    subprocess.run([str(tmp / name), case], cwd=tmp, check=True, timeout=15)
                print(f"PASS {len(PSRAM_CASES)} simulated PSRAM cases")
            else:
                subprocess.run([str(tmp / name)], cwd=tmp, check=True, timeout=15)


if __name__ == "__main__":
    main()
