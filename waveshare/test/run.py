"""Test Waveshare board, audio and platform drivers on simulated buses without physical I/O."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent


def adapt(source):
    text = source.read_text()
    for old, new, count in (
        ('#include "hw.h"', '', 1),
        ('__asm__ volatile("memw" ::: "memory");', '(void)0;', 1),
        ('__asm__ volatile ("memw" ::: "memory");', '(void)0;', int(source.name == 'audio.c')),
        ('==12,"', '==3*sizeof(void*),"', 1),
    ):
        if text.count(old) != count:
            raise ValueError(f"Review the test boundary for {source.name}")
        text = text.replace(old, new)
    return text


def platform(source):
    text = source.read_text()
    start = text.index('WEAK void *memset(')
    stop = text.index('void device_feed(void)')
    # The host supplies libc, app and clock functions. The actual protocol,
    # button queue, framebuffer boundaries and timer logic remain intact.
    text = text[:start] + text[stop:]
    return text.replace('#include "hw.h"', '')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--device', type=Path, default=HERE.parent / 'device')
    parser.add_argument('--sanitize', action='store_true')
    args = parser.parse_args()
    device = args.device.resolve()
    if Path(tempfile.gettempdir()).resolve().is_relative_to(HERE.parents[1]):
        parser.error("use a TMPDIR outside the source tree")
    with tempfile.TemporaryDirectory(prefix="waveshare-board-") as folder:
        tmp = Path(folder)
        for name in ('board', 'audio'):
            (tmp / (name + '.inc')).write_text(adapt(device / (name + '.c')))
        cmd = [os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
               '-I', str(device), '-I', folder, str(HERE / 'test.c'), '-o', 'test']
        if args.sanitize:
            cmd += ['-fsanitize=address,undefined', '-fno-omit-frame-pointer',
                    '-fno-sanitize-recover=all']
        env = dict(os.environ, TMPDIR=folder)
        subprocess.run(cmd, env=env, cwd=tmp, check=True, timeout=45)
        cases = ['normal', 'clock-held', 'absent-pmic', 'optional-absent', 'absent-codec',
                 'i2s-stall', 'update-stall', 'spi-stall', 'bad-descriptor', 'missing-eof', 'fifo',
                 'dma-stall']
        for case in cases:
            subprocess.run([str(tmp / 'test'), case], env=env, cwd=tmp, check=True, timeout=12)
        print(f"PASS {len(cases)} simulated board cases, including both complete 466x466 orientations", flush=True)
        (tmp / 'platform.inc').write_text(platform(device / 'platform.c'))
        cmd[cmd.index(str(HERE / 'test.c'))] = str(HERE / 'platform_test.c')
        subprocess.run(cmd, env=env, cwd=tmp, check=True, timeout=45)
        subprocess.run([str(tmp / 'test')], env=env, cwd=tmp, check=True, timeout=12)


if __name__ == "__main__":
    main()
