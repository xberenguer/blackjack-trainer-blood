"""Exercise both flasher contracts with synthetic, non-bootable ESP images."""
import hashlib
import json
from pathlib import Path
import struct
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import firmware_release as fw

COMMIT = "1" * 40
VERSION = "1.2.3"


def fixture(device):
    stick = device == "sticks3"
    data = bytearray(24)
    data[:4] = b"\xe9\x03" + (b"\x00\x3f" if stick else b"\x02\x5f")
    data[12] = 9
    data[23] = 1
    descriptor = bytearray(256)
    descriptor[:4] = bytes.fromhex("3254cdab")
    descriptor[16:48] = (VERSION + "-blood").encode().ljust(32, b"\0")
    descriptor[48:80] = ("bj-blood-" + device).encode().ljust(32, b"\0")
    descriptor[144:176] = hashlib.sha256(device.encode()).digest()
    checksum = 0xEF
    for address, payload in ((0x3C000020, descriptor), (0x40378000, b"test"),
                             (0x42280020, b"demo")):
        data.extend(struct.pack("<II", address, len(payload)))
        data.extend(payload)
        for x in payload:
            checksum ^= x
    data.extend(bytes(15 - len(data) % 16) + bytes([checksum]))
    data.extend(hashlib.sha256(data).digest())
    record = dict(version=VERSION, firmware=VERSION + "-blood", type="app-only",
                  menu="v" + VERSION, offset="0x10000" if stick else "0x200000", limit="0x770000",
                  files={"blood.bin": dict(bytes=len(data), sha256=fw.sha(data)),
                         "blood.elf": dict(sha256=descriptor[144:176].hex())})
    return bytes(data), record


class FirmwareRelease(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.out = self.root / "release"
        self.stock, self.stick, self.round = [self.root / name for name in ("old", "small", "big")]
        self.lock = {}
        for device, key, path in (("sticks3", "private_build", self.stick),
                                  ("waveshare175c", "waveshare", self.round)):
            data, self.lock[key] = fixture(device)
            path.write_bytes(data)
        prefix = bytearray(b"\xff" * fw.PREFIX_SIZE)
        for i, (kind, sub, address, size, label) in enumerate(fw.STICK_MAP):
            struct.pack_into("<HBBII16sI", prefix, 0x8000 + i * 32, 0x50AA, kind, sub,
                             address, size, label.encode(), 0)
        stock = bytes(prefix) + b"old application"
        self.stock.write_bytes(stock)
        self.lock["upstream"] = dict(files={"blackjack-sticks3-install.bin":
                                           dict(bytes=len(stock), sha256=fw.sha(stock))})
        licenses = b"synthetic license text"
        overrides = patch.multiple(fw, PREFIX_SHA=fw.sha(prefix), LICENSES_SHA=fw.sha(licenses),
                                   LICENSES_SIZE=len(licenses), license_texts=lambda: licenses)
        overrides.start()
        self.addCleanup(overrides.stop)

    def build(self):
        fw.build(self.out, self.stock, self.stick, self.round, self.lock, COMMIT)

    def test_two_boards_without_private_regions(self):
        self.build()
        m = json.loads((self.out / fw.MANIFEST).read_bytes())
        self.assertEqual((m["project"], m["repository"], m["tag"], m["commit"]),
                         ("blackjack-blood", "xberenguer/blackjack-trainer-blood",
                          "v" + VERSION, COMMIT))
        stick, wave = m["releases"]
        self.assertEqual([stick["device"], wave["device"]], ["sticks3", "waveshare175c"])
        self.assertEqual([part["address"] for part in stick["parts"]], [0, 0x8000, 0xE000, 0x10000])
        self.assertEqual([part["address"] for part in wave["parts"]], [0x200000])
        self.assertEqual((self.out / fw.INSTALL).read_bytes(),
                         self.stock.read_bytes()[:0x10000] + self.stick.read_bytes())
        self.assertEqual((self.out / fw.ROUND).read_bytes(), self.round.read_bytes())
        for line in (self.out / fw.SUMS).read_text().splitlines():
            digest, name = line.split()
            self.assertEqual(fw.sha((self.out / name).read_bytes()), digest)
        self.assertIn("Cadence", (self.out / fw.NOTICES).read_text())

    def test_reproducibility_and_no_overwrite(self):
        self.build()
        with self.assertRaisesRegex(ValueError, "already exists"):
            self.build()
        other = self.root / "second"
        fw.build(other, self.stock, self.stick, self.round, self.lock, COMMIT)
        for p in self.out.iterdir():
            self.assertEqual((other / p.name).read_bytes(), p.read_bytes())

    def test_wrong_pin_rejected_without_partial_outputs(self):
        for path in (self.stick, self.round, self.stock):
            with self.subTest(asset=path.name):
                saved = path.read_bytes()
                path.write_bytes(saved + b"extra data")
                with self.assertRaisesRegex(ValueError, "release lock"):
                    self.build()
                self.assertFalse(self.out.exists())
                path.write_bytes(saved)

    def test_digest_does_not_override_device_contract(self):
        # A mistaken digest update must not authorize mismatched hardware or ELF.
        for pos, reason in [(3, "chip"), (48, "descriptor"), (80, "descriptor"),
                            (176, "ELF"), (256, "checksum"), (-33, "checksum"), (-1, "digest")]:
            with self.subTest(offset=pos):
                data = bytearray(self.round.read_bytes())
                data[pos] ^= 1
                if pos != -1:
                    data[-32:] = hashlib.sha256(data[:-32]).digest()
                record = self.lock["waveshare"]
                record["files"]["blood.bin"]["sha256"] = fw.sha(data)
                with self.assertRaisesRegex(ValueError, reason):
                    fw.check_app(data, record, "waveshare175c", VERSION)

    def test_legacy_boundary(self):
        with self.assertRaisesRegex(ValueError, "safe write range"):
            fw.check_app(bytes(0x570001), self.lock["waveshare"], "waveshare175c", VERSION)
        with self.assertRaisesRegex(ValueError, "safe write range"):
            fw.check_app(bytes(0x600001), self.lock["private_build"], "sticks3", VERSION)

    def test_partition_or_nvs_never_derived_from_input(self):
        for address in (0x8002, 0x9001):
            data = bytearray(self.stock.read_bytes()[:fw.PREFIX_SIZE])
            data[address] ^= 1
            with patch.object(fw, "PREFIX_SHA", fw.sha(data)), self.assertRaises(ValueError):
                fw.check_prefix(data)

    def test_reject_different_commit_or_file_changes(self):
        self.build()
        with self.assertRaises(ValueError):
            fw.verify(self.out, self.lock, "2" * 40)
        for path in self.out.iterdir():
            with self.subTest(name=path.name):
                saved = path.read_bytes()
                path.write_bytes(saved[:-1] + bytes([saved[-1] ^ 1]))
                with self.assertRaises(ValueError):
                    fw.verify(self.out, self.lock, COMMIT)
                path.write_bytes(saved)

    def test_reject_unlisted_or_linked_files(self):
        self.build()
        stray = self.out / "unexpected.bin"
        stray.write_bytes(b"")
        with self.assertRaisesRegex(ValueError, "file set"):
            fw.verify(self.out, self.lock, COMMIT)
        stray.unlink()
        app = self.out / fw.STICK
        app.unlink()
        app.symlink_to(self.stick)
        with self.assertRaisesRegex(ValueError, "regular file"):
            fw.verify(self.out, self.lock, COMMIT)

    def test_reject_wrong_release(self):
        for bad in ("not-a-commit", "0" * 40, "1" * 39):
            with self.assertRaisesRegex(ValueError, "Git commit"):
                fw.build(self.out, self.stock, self.stick, self.round, self.lock, bad)
        self.lock["waveshare"]["version"] = "0.0.0"
        with self.assertRaisesRegex(ValueError, "release lock"):
            self.build()


if __name__ == "__main__":
    unittest.main()
