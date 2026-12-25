"""Synthetic flash only. No application assets, saved data, ports or USB calls."""

import contextlib
import hashlib
import io
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
import zlib

import esptool

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "device")]
import install as tool
import verify

MAC = "02:00:00:00:00:01"
BANK = b"synthetic assets" * 32
ELF = b"synthetic ELF"


def image(version=b"1.0.3-blood"):
    data = bytearray(24)
    data[0:4] = bytes.fromhex("e905003f")
    struct.pack_into("<I", data, 4, 0x40378004)
    data[12] = 9
    data[23] = 1
    drom = bytearray(0x27ffe0)
    drom[:4] = bytes.fromhex("3254cdab")
    drom[16:48] = version.ljust(32, b"\0")
    drom[48:80] = b"bj-blood-sticks3".ljust(32, b"\0")
    drom[144:176] = hashlib.sha256(ELF).digest()
    drom[180] = 16
    drom[256:256 + len(BANK)] = BANK
    checksum = 0xef
    for address, segment in ((0x3c000020, drom), (0, bytes(16)), (0x42280020, b"6" * 64),
                             (0x40378000, bytes(64)), (0x3fc90000, bytes(64))):
        data += struct.pack("<II", address, len(segment)) + segment
        for byte in segment:
            checksum ^= byte
    data += bytes(15 - len(data) % 16) + bytes([checksum])
    return bytes(data) + hashlib.sha256(data).digest()


def fake_flash():
    raw = bytearray(b"\xa5" * tool.SIZE)
    raw[0x8040:0x8060] = struct.pack("<HBBII16sI", 0x50aa, 0, 16, tool.APP, 0x600000, b"app0", 0)
    return bytes(raw)


class Memory:
    """Only the fields and methods used by esptool 4.9.0's write_flash command."""

    CHIP_NAME = "ESP32-S3"
    IMAGE_CHIP_ID = 9
    BOOTLOADER_FLASH_OFFSET = 0
    FLASH_SECTOR_SIZE = 4096
    FLASH_WRITE_SIZE = 0x4000
    IS_STUB = True
    secure_download_mode = False
    sync_stub_detected = False
    stub_is_disabled = False

    def __init__(self, data):
        self.data = data
        self.flags = self.writes = self.resets = self.reads = 0
        self.bad_read = 0

    def read_mac(self):
        return bytes.fromhex(MAC.replace(":", ""))

    def get_chip_description(self):
        return "ESP32-S3-PICO-1 (LGA56) (revision v0.1)"

    def get_security_info(self):
        return dict(chip_id=9, flags=self.flags, flash_crypt_cnt=0)

    def get_flash_cap(self):
        return 1

    get_psram_cap = uses_usb_jtag_serial = get_flash_cap

    def get_secure_boot_enabled(self):
        return False

    get_flash_encryption_enabled = get_encrypted_download_disabled = get_secure_boot_enabled

    def get_major_chip_version(self):
        return 0

    def flash_id(self):
        return 0x174001

    def flash_defl_begin(self, size, count, offset):
        self.writes += 1
        self.start, self.size = offset, size
        self.compressed = bytearray()
        return (count + self.FLASH_WRITE_SIZE - 1) // self.FLASH_WRITE_SIZE

    def flash_defl_block(self, chunk, seq, timeout):
        self.compressed.extend(chunk)

    def read_reg(self, addr, timeout):
        data = zlib.decompress(self.compressed)
        if len(data) != self.size or self.start != tool.APP or self.size % tool.SECTOR:
            raise ValueError("bad write extent")
        self.data = self.data[:self.start] + data + self.data[self.start + self.size:]

    def flash_md5sum(self, addr, length):
        return hashlib.md5(self.data[addr:addr + length], usedforsecurity=False).hexdigest()

    def flash_begin(self, size, addr):
        if size or addr:
            raise ValueError("unexpected uncompressed write")

    def flash_defl_finish(self, reboot):
        if reboot:
            raise ValueError("unexpected restart")

    def read_flash(self, offset, length):
        if offset or length != tool.SIZE:
            raise ValueError("expected full read")
        self.reads += 1
        return self.data if self.reads != self.bad_read else self.data[:-1] + b"?"

    def watchdog_reset(self):
        self.resets += 1


class Installer(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if esptool.__version__ != "4.9.0":
            raise RuntimeError("Requires esptool 4.9.0")
        cls.original, cls.app = fake_flash(), image()
        hashes = [(a, b, tool.sha(cls.original[a:b])) for a, b, _ in tool.LAYOUT]
        for mocked in (patch.object(tool, "LAYOUT", hashes),
                       patch.object(tool, "STOCK_SHA", tool.sha(cls.original[tool.APP:tool.APP + tool.STOCK_LEN])),
                       patch.object(verify, "FILES", [("synthetic", len(BANK), tool.sha(BANK))]),
                       patch.object(tool, "connection", side_effect=AssertionError("No USB allowed"))):
            mocked.start()
            cls.addClassCleanup(mocked.stop)

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.directory = Path(tmp.name).resolve()
        self.out = self.directory / "install"
        self.out.mkdir(mode=0o700)
        self.dev = Memory(self.original)
        self.opts = SimpleNamespace(mac=MAC, action="install", sha256=tool.sha(self.app), interrupted_sha256=None)

    def run_action(self, previous=None):
        with contextlib.redirect_stdout(io.StringIO()):
            tool.transaction(self.opts, self.app, previous, self.out, self.dev,
                             lambda: tool.check_chip(self.dev, MAC, rom=False), esptool.write_flash)

    def test_previous_build_only_for_verified_recovery(self):
        previous = image(b"1.0.2-blood")
        digest = tool.sha(previous)
        with self.assertRaises(ValueError):
            tool.check_image(previous, digest, for_recovery=True)
        for pin in ("V102_APP_SHA", "V102_ROUND_REVISION_SHA"):
            with patch.object(tool, pin, digest):
                tool.check_image(previous, digest, for_recovery=True)
                with self.assertRaises(ValueError):
                    tool.check_image(previous, digest)

    def test_build_and_tamper(self):
        syms = dict(device_entry=0x40378004, device_main=0x42280020, device_vectors=0x40378000,
                    device_bank=0x3c000120, device_bank_end=0x3c000120 + len(BANK),
                    device_pixels=0x3fc90100, snapshot=0x3fca0100, device_state=0x3fcb0100)
        syms.update({"__bss_start": 0x3fc90100, "__bss_end": 0x3fcd0000, "__stack_top": 0x3fce0000})
        syms.update({"bj_" + name: 0x42280024 for name in ("boot", "step", "draw", "focus", "colors", "study")})
        (self.out / "blood.sym").write_text("".join(f"{v:x} T {k}\n" for k, v in syms.items()))
        (self.out / "blood.bin").write_bytes(self.app)
        (self.out / "blood.elf").write_bytes(ELF)
        (self.out / "blood.sha256").write_text(f"{self.opts.sha256}  blood.bin\n{tool.sha(ELF)}  blood.elf\n")
        bank = self.out / "bank.bin"
        bank.write_bytes(BANK)
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(tool.build(self.out, bank, self.opts.sha256), self.app)
        with self.assertRaises(ValueError):
            tool.build(self.out, bank, "0" * 64)
        bank.write_bytes(b"bad")
        with self.assertRaises(SystemExit):
            tool.build(self.out, bank, self.opts.sha256)

    def test_version_is_checked_even_with_a_matching_digest(self):
        tool.check_image(self.app, self.opts.sha256)
        legacy = bytearray(self.app[:-32])
        legacy[48:80] = b"0.12.24-blood".ljust(32, b"\0")
        legacy = bytes(legacy) + hashlib.sha256(legacy).digest()
        digest = tool.sha(legacy)
        with self.assertRaises(ValueError):
            tool.check_image(legacy, digest)
        with self.assertRaises(ValueError):
            tool.check_image(legacy, digest, for_recovery=True)
        with patch.object(tool, "LEGACY_APP_SHA", digest):
            tool.check_image(legacy, digest, for_recovery=True)
            with self.assertRaises(ValueError):
                tool.check_image(legacy, digest)

    def test_v101_recognized_only_for_its_own_backup(self):
        old = bytearray(self.app[:-32])
        old[48:80] = b"1.0.1-blood".ljust(32, b"\0")
        old = bytes(old) + hashlib.sha256(old).digest()
        digest = tool.sha(old)
        with self.assertRaises(ValueError):
            tool.check_image(old, digest, for_recovery=True)
        with patch.object(tool, "V101_APP_SHA", digest):
            tool.check_image(old, digest, for_recovery=True)
            with self.assertRaises(ValueError):
                tool.check_image(old, digest)

    def test_v100_recognized_only_for_its_own_backup(self):
        old = bytearray(self.app[:-32])
        old[48:80] = b"1.0.0-blood".ljust(32, b"\0")
        old = bytes(old) + hashlib.sha256(old).digest()
        digest = tool.sha(old)
        with self.assertRaises(ValueError):
            tool.check_image(old, digest, for_recovery=True)
        with patch.object(tool, "V100_APP_SHA", digest):
            tool.check_image(old, digest, for_recovery=True)
            with self.assertRaises(ValueError):
                tool.check_image(old, digest)

    def test_install_verify_restore(self):
        self.run_action()
        self.assertEqual(self.dev.WRITE_FLASH_ATTEMPTS, 1)
        self.assertEqual((self.dev.reads, self.dev.writes, self.dev.resets), (3, 1, 1))
        self.assertEqual(self.dev.data[:tool.APP], self.original[:tool.APP])
        end = tool.APP + len(self.app)
        self.assertNotEqual(end % tool.SECTOR, 0)
        self.assertEqual(self.dev.data[end:], self.original[end:])
        self.opts.action = "verify"
        self.run_action()
        self.assertEqual(self.dev.writes, 1)
        _, before, after = tool.recovery(self.out, MAC, self.opts.sha256, tool.sha(self.original))
        self.assertEqual(after, self.dev.data)
        self.out = self.directory / "restore"
        self.out.mkdir(mode=0o700)
        self.opts.action = "restore"
        self.run_action((before, after))
        self.assertEqual(self.dev.data, self.original)
        self.assertEqual(self.dev.writes, 2)

    def test_pair_and_security(self):
        self.dev.IS_STUB = False
        tool.check_chip(self.dev, MAC, rom=True)
        with self.assertRaises(ValueError):
            tool.check_chip(self.dev, "02:00:00:00:00:02", rom=True)
        self.dev.flags = 4
        with self.assertRaises(ValueError):
            tool.check_chip(self.dev, MAC, rom=True)
        self.dev.flags = 0
        self.dev.secure_download_mode = True
        with self.assertRaises(ValueError):
            tool.check_chip(self.dev, MAC, rom=True)

    def test_unrecognized_or_truncated_flash(self):
        for p in (0, 0x8040, 0xe010, tool.APP):
            self.dev.data = self.original[:p] + b"?" + self.original[p+1:]
            with self.assertRaises(ValueError):
                self.run_action()
        self.dev.data = self.original[:-1]
        with self.assertRaises(ValueError):
            self.run_action()
        self.assertEqual(self.dev.writes, 0)

    def test_failed_second_read(self):
        self.dev.bad_read = 2
        with self.assertRaises(ValueError):
            self.run_action()
        self.assertEqual(self.dev.writes, 0)

    def test_no_write_after_disk_failure(self):
        with patch.object(tool, "save", side_effect=OSError("no space")), self.assertRaises(OSError):
            self.run_action()
        self.assertEqual(self.dev.writes, 0)

    def test_pair_lost_immediately_before_write(self):
        def guard():
            if self.dev.reads == 2:
                raise ValueError("Serial connection changed")
        with self.assertRaisesRegex(ValueError, "connection changed"), contextlib.redirect_stdout(io.StringIO()):
            tool.transaction(self.opts, self.app, None, self.out, self.dev, guard, esptool.write_flash)
        self.assertEqual(self.dev.writes, 0)
        self.assertEqual((self.out / "flash.bin").read_bytes(), self.original)

    def test_reject_unknown_app_even_with_hash(self):
        expected, _ = tool.install_plan(self.original, self.app, MAC)
        self.opts.action = "restore"
        self.dev.data = self.original[:tool.APP] + b"?" + self.original[tool.APP + 1:]
        self.opts.interrupted_sha256 = tool.sha(self.dev.data)
        with self.assertRaisesRegex(ValueError, "Unknown app content"):
            self.run_action((self.original, expected))
        self.assertEqual(self.dev.writes, 0)

    def test_no_restart_after_readback_mismatch(self):
        self.dev.bad_read = 3
        with self.assertRaises(ValueError):
            self.run_action()
        self.assertEqual((self.dev.writes, self.dev.resets), (1, 0))

    def test_reject_tampered_recovery_or_wrong_pair(self):
        self.run_action()
        args = self.opts.sha256, tool.sha(self.original)
        with self.assertRaises(ValueError):
            tool.recovery(self.out, "02:00:00:00:00:02", *args)
        (self.out / "rollback.bin").unlink()
        (self.out / "rollback.bin").write_bytes(b"bad")
        with self.assertRaises(ValueError):
            tool.recovery(self.out, MAC, *args)

    def test_partial_recovery_and_unrelated_change(self):
        expected, _ = tool.install_plan(self.original, self.app, MAC)
        self.opts.action = "restore"
        self.dev.data = expected[:tool.APP + 4096] + self.original[tool.APP + 4096:]
        with self.assertRaises(ValueError):
            self.run_action((self.original, expected))
        self.opts.interrupted_sha256 = tool.sha(self.dev.data)
        self.dev.data = self.dev.data[:-1] + b"?"
        with self.assertRaises(ValueError):
            self.run_action((self.original, expected))
        self.assertEqual(self.dev.writes, 0)
        self.dev.data = self.dev.data[:-1] + self.original[-1:]
        self.run_action((self.original, expected))
        self.assertEqual(self.dev.data, self.original)


if __name__ == "__main__":
    unittest.main()
