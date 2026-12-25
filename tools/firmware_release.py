"""Package or verify both Blood applications against release.lock.json, entirely offline.

Build mode requires --stock (the pinned official StickS3 install image), --stick
and --waveshare (the respective blood.bin files) and --out (a new directory).
Verification needs only --verify DIR and the same source checkout. The Git commit
defaults to clean HEAD. An explicit --commit also works in a source archive.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PROJECT = "blackjack-blood"
REPO = "xberenguer/blackjack-trainer-blood"
STICK = PROJECT + "-sticks3-app.bin"
INSTALL = PROJECT + "-sticks3-install.bin"
ROUND = PROJECT + "-waveshare175c-app.bin"
NOTICES = "FIRMWARE-NOTICES.txt"
MANIFEST = "flasher-release.json"
SUMS = "SHA256SUMS"
PREFIX_SIZE = 0x10000
# Complete, clean 64 KiB prefix of the v0.12.24 StickS3 installer.
PREFIX_SHA = "b691f9681933cdc227e9dc18d85de32e5eb2de4c690d961d99edcbd2cc3820db"
LICENSES_SIZE = 76841
LICENSES_SHA = "711e114ccbe99afd0af3fd661f48c05a656ee9f2189f7837ade98b9f21973826"
STICK_MAP = (
    (1, 2, 0x9000, 0x5000, "nvs"),
    (1, 0, 0xE000, 0x2000, "otadata"),
    (0, 16, 0x10000, 0x600000, "app0"),
    (1, 130, 0x610000, 0x160000, "reserved"),
    (1, 65, 0x770000, 0x80000, "rustresume"),
    (1, 64, 0x7F0000, 0x2000, "rustsave"),
)
ROUND_MAP = (
    (1, 2, 0x9000, 0x32000, "nvsfactory"),
    (1, 2, 0x3B000, 0xD2000, "nvs"),
    (1, 0, 0x10D000, 0x2000, "otadata"),
    (1, 1, 0x10F000, 0x1000, "phy_init"),
    (1, 130, 0x110000, 0xF0000, "model"),
    (0, 0, 0x200000, 0x600000, "factory"),
    (1, 130, 0x800000, 0x800000, "storage"),
)


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def read(path, limit):
    require(not path.is_symlink() and path.is_file(), f"Expected a regular file for {path.name}")
    with path.open("rb") as src:
        data = src.read(limit + 1)
    require(len(data) <= limit, f"{path.name} is too large")
    return data


def pinned(data, record, name):
    require(len(data) == record["bytes"] and sha(data) == record["sha256"],
            f"{name} differs from the release lock")


def check_prefix(data):
    require(len(data) == PREFIX_SIZE and sha(data) == PREFIX_SHA, "Unapproved installer prefix")
    require(data[0x9000:0xE000] == b"\xff" * 0x5000, "Installer NVS gap contains data")
    for i, (kind, subtype, offset, size, label) in enumerate(STICK_MAP):
        entry = struct.pack("<HBBII16sI", 0x50AA, kind, subtype, offset, size, label.encode(), 0)
        at = 0x8000 + i * 32
        require(data[at:at+32] == entry, "StickS3 partition table differs")


def check_app(data, record, device, version):
    stick = device == "sticks3"
    offset = 0x10000 if stick else 0x200000
    end = 0x610000 if stick else 0x770000
    require(256 < len(data) and offset + ((len(data) + 4095) & ~4095) <= end,
            f"{device} image outside the safe write range")
    require(record["version"] == version and record["firmware"] == version + "-blood"
            and record["type"] == "app-only" and int(record["offset"], 16) == offset
            and (stick or int(record["limit"], 16) == end), f"Unexpected {device} release lock")
    files = record["files"]
    pinned(data, files["blood.bin"], device)
    require(data[0] == 0xE9 and 3 <= data[1] <= 16 and data[12:14] == b"\x09\x00"
            and data[2:4] == (b"\x00\x3f" if stick else b"\x02\x5f") and data[23] == 1,
            f"Wrong chip, flash mode or capacity for {device}")
    require(data[32:36] == bytes.fromhex("3254cdab")
            and data[48:80] == record["firmware"].encode().ljust(32, b"\0")
            and data[80:112] == ("bj-blood-" + device).encode().ljust(32, b"\0")
            and data[176:208].hex() == files["blood.elf"]["sha256"],
            f"Incorrect {device} descriptor, version or ELF digest")
    require(sha(data[:-32]) == data[-32:].hex(), f"Invalid {device} ESP digest")
    pos, checksum = 24, 0xEF
    for _ in range(data[1]):
        require(pos + 8 <= len(data) - 33, "Incomplete ESP segment header")
        size = struct.unpack_from("<I", data, pos + 4)[0]
        pos += 8
        require(0 < size <= len(data) - 33 - pos and size % 4 == 0, "Invalid ESP segment size")
        for byte in data[pos:pos+size]:
            checksum ^= byte
        pos += size
    require((pos | 15) == len(data) - 33 and not any(data[pos:-33]) and checksum == data[-33],
            f"Invalid {device} ESP checksum or padding")


def license_texts():
    tools = Path(os.environ.get("BLOOD_ESP_TOOLS", ROOT.parent / ".local"))
    gcc = tools / "packages/xtensa-esp32s3-elf/share/licenses/gcc"
    supplied = Path(os.environ.get("SUPPLIED", tools / "supplied"))
    compiler = os.environ.get("BLOOD_BIN")
    if not compiler:
        command = shutil.which("blood")
        require(command, "Set BLOOD_BIN to the directory containing the Blood licenses")
        compiler = Path(command).resolve().parent
    blood = Path(compiler)
    licenses = (gcc / "COPYING3", gcc / "COPYING.RUNTIME",
                supplied / "docs/licenses/esp-hal-LICENSE-APACHE",
                blood / "LICENSE", blood / "THIRD-PARTY-NOTICES.md", blood / "UNICODE-LICENSE.txt")
    return b"\n".join(read(path, 65536) for path in licenses)


def notices(commit, licenses):
    require(len(licenses) == LICENSES_SIZE and sha(licenses) == LICENSES_SHA,
            "Firmware license texts differ")
    startup = (ROOT / "device/boot.S").read_text().split("*/", 1)[0] + "*/"
    require("Permission is hereby granted" in startup and "Cadence" in startup,
            "Missing startup license")
    return f"""Blackjack Trainer in Blood
Source and project notices
https://github.com/{REPO}/blob/{commit}/NOTICE.md

Adapted from xberenguer's Blackjack Trainer v0.12.24. Both applications embed
the original fonts, sprites, sounds and study material. Those materials and
their marks retain their respective owners' rights. See the provenance notes
https://github.com/xberenguer/blackjack-trainer/blob/v0.12.24/docs/THIRD_PARTY.md

The StickS3 installer uses the original public bootloader, partition table and
OTA initializer from that release. The Waveshare file contains only the app.
The applications link GCC runtime helpers from the Espressif GCC 8.4.0
toolchain esp-2021r2-patch5. The license texts below include the startup
notice, GNU GPL v3, GCC Runtime Library Exception, Apache License 2.0 and the
Blood 0.0.22 compiler distribution's MIT, third-party and Unicode notices.
Each applies only to its respective components.

{startup}

""".encode() + licenses


def package(lock, commit, stick, wave, prefix, licenses):
    require(re.fullmatch(r"[0-9a-f]{40}", commit) and int(commit, 16), "Invalid Git commit")
    version = lock["private_build"]["version"]
    require(re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version), "Expected a stable version")
    require(tuple(map(int, version.split("."))) >= (1, 0, 3), "Unsupported flasher version")
    require(lock["private_build"]["menu"] == "v" + version
            and lock["waveshare"]["menu"] in (version, "v" + version), "Menu labels differ")
    check_prefix(prefix)
    check_app(stick, lock["private_build"], "sticks3", version)
    check_app(wave, lock["waveshare"], "waveshare175c", version)
    files = {STICK: stick, INSTALL: prefix + stick, ROUND: wave}

    def row(device, names, slices, partitions):
        return dict(device=device, version=version, contract=f"blackjack-{device}-v1",
                    files=[dict(id=k, url=k, bytes=len(files[k]), sha256=sha(files[k]))
                           for k in names],
                    parts=[dict(file=k, sourceOffset=s, length=n, address=a, kind=kind)
                           for k, s, n, a, kind in slices],
                    partitions=[dict(type=t, subtype=s, offset=o, size=n, label=l, flags=0)
                                for t, s, o, n, l in partitions])

    # No NVS slice, no readback regions, and no Waveshare bootstrap data.
    entries = [
        row("sticks3", [STICK, INSTALL], [
            (INSTALL, 0, 0x8000, 0, "bootloader"),
            (INSTALL, 0x8000, 0x1000, 0x8000, "partitions"),
            (INSTALL, 0xE000, 0x2000, 0xE000, "ota"),
            (STICK, 0, len(stick), 0x10000, "application"),
        ], STICK_MAP),
        row("waveshare175c", [ROUND], [
            (ROUND, 0, len(wave), 0x200000, "application"),
        ], ROUND_MAP),
    ]
    manifest = dict(schemaVersion=1, project=PROJECT, repository=REPO,
                    tag="v" + version, commit=commit, releases=entries)
    files[MANIFEST] = (json.dumps(manifest, indent=2) + "\n").encode()
    files[NOTICES] = notices(commit, licenses)
    files[SUMS] = "".join(f"{sha(data)}  {name}\n" for name, data in files.items()).encode()
    return files


def verify(folder, lock, commit):
    limits = {STICK: 0x600000, INSTALL: 0x610000, ROUND: 0x570000, MANIFEST: 65536,
              SUMS: 65536, NOTICES: 131072}
    require(not folder.is_symlink() and {p.name for p in folder.iterdir()} == set(limits),
            "Unexpected firmware release file set")
    actual = {name: read(folder / name, limit) for name, limit in limits.items()}
    # The pinned license digest permits verification without a toolchain.
    expected = package(lock, commit, actual[STICK], actual[ROUND],
                       actual[INSTALL][:PREFIX_SIZE], actual[NOTICES][-LICENSES_SIZE:])
    for name, data in expected.items():
        require(data == actual[name], f"{name} differs from the expected package")


def build(output, stock, stick, wave, lock, commit):
    require(not output.exists() and not output.is_symlink(), "Output already exists")
    prefix_source = read(stock, 0x610000)
    pinned(prefix_source, lock["upstream"]["files"]["blackjack-sticks3-install.bin"],
           "Official v0.12.24 StickS3 installer")
    files = package(lock, commit, read(stick, 0x600000), read(wave, 0x570000),
                    prefix_source[:PREFIX_SIZE], license_texts())
    with tempfile.TemporaryDirectory(dir=output.parent) as stage:
        folder = Path(stage) / "firmware"
        folder.mkdir()
        for name, data in files.items():
            (folder / name).write_bytes(data)
        verify(folder, lock, commit)
        folder.rename(output)


def main():
    os.umask(0o077)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--commit", help="full source commit, default clean HEAD")
    parser.add_argument("--verify", type=Path, help="validate an existing release directory")
    parser.add_argument("--out", type=Path)
    parser.add_argument("--stock", type=Path, help="official v0.12.24 blackjack-sticks3-install.bin")
    parser.add_argument("--stick", type=Path, help="built StickS3 blood.bin")
    parser.add_argument("--waveshare", type=Path, help="built Waveshare blood.bin")
    args = parser.parse_args()
    build_args = (args.out, args.stock, args.stick, args.waveshare)
    if (args.verify and any(build_args)) or (not args.verify and not all(build_args)):
        parser.error("use --verify DIR, or specify --out, --stock, --stick and --waveshare")
    commit = args.commit
    if commit is None:
        git = ["git", "-C", str(ROOT)]
        require(not subprocess.check_output(git + ["status", "--porcelain"]),
                "Expected a clean source checkout")
        commit = subprocess.check_output(git + ["rev-parse", "HEAD"], text=True).strip()
    lock = json.loads((ROOT / "release.lock.json").read_text())
    if args.verify:
        verify(args.verify, lock, commit)
    else:
        build(*build_args, lock, commit)
    print(f"Verified both firmware targets for {REPO} v{lock['private_build']['version']} at {commit}")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, TypeError, OSError, subprocess.CalledProcessError) as exc:
        raise SystemExit(f"Release check failed — {exc}") from exc
