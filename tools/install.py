"""Paired StickS3 only. Verify, install over stock v0.12.24, or restore an install."""

import argparse
import contextlib
import hashlib
import io
import json
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import sys
import tempfile
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
SIZE, SECTOR, APP, LIMIT = 0x800000, 0x1000, 0x10000, 0x610000
# Complete release ranges including erased padding. NVS is deliberately excluded.
LAYOUT = (
    (0, 0x8000, "1f17df07c6b030fa71df24718b4101852f7d1cae0da9078e08db3689e8b46ac4"),
    (0x8000, 0x9000, "e51790389040404c45f79582ed20a5d363b3e4a24a6cb5c7b88c1e8a13c50562"),
    (0xe000, APP, "f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0"),
)
STOCK_LEN = 3390432
STOCK_SHA = "c145e3d12a5a49bfdc915745d611f1fbb0a141d477ee78e3d39584b8c4e74e0c"


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def layout(data):
    require(len(data) == SIZE, "Expected an exact 8 MiB read")
    for start, end, expected in LAYOUT:
        require(sha(data[start:end]) == expected, f"Unexpected release range at {start:#x}")
    require(data[0x8040:0x8060] == bytes.fromhex("aa5000100000010000006000")
            + b"app0".ljust(16, b"\0") + bytes(4), "Unexpected app0 partition")


def stock(data):
    layout(data)
    require(sha(data[APP:APP + STOCK_LEN]) == STOCK_SHA, "Expected stock v0.12.24 app")


# Prior builds are recognized only for validating their existing recovery sets.
V102_APP_SHA = "af4be06e6e5573f6c47cc9492807d3425ce5b53cfc249d2acdd151a8a56cd4c1"
V102_ROUND_REVISION_SHA = "98666ab61554e4e60d428c74c58a0325a3b757cfe9079924e293ea7cf577e65d"
V101_APP_SHA = "82337ce44819190af8e9156b2d9120883738e1f4fd6e3bab81e16cf71e224a6a"
V100_APP_SHA = "a7b70e0926c9e954ceb6916f8394d241bd4276212b19d1af0c2462f2f8954e1b"
LEGACY_APP_SHA = "4a2f951e7f2eb3b8bd7dbe41f4ff00d4a880fa4a1093dddb049ddd5bcfc38b9a"


def check_image(image, expected, *, for_recovery=False):
    version = b"1.0.3-blood"
    if for_recovery:
        version = {V102_APP_SHA: b"1.0.2-blood", V102_ROUND_REVISION_SHA: b"1.0.2-blood",
                   V101_APP_SHA: b"1.0.1-blood", LEGACY_APP_SHA: b"0.12.24-blood", V100_APP_SHA: b"1.0.0-blood"}.get(expected, version)
    require(0x100000 < len(image) <= LIMIT - APP and sha(image) == expected, "Wrong Blood image")
    require(image[:1] == b"\xe9" and image[2:4] == b"\0\x3f"
            and image[12:14] == b"\x09\0" and image[23] == 1
            and image[32:36] == bytes.fromhex("3254cdab")
            and image[48:80] == version.ljust(32, b"\0")
            and image[80:112].rstrip(b"\0") == b"bj-blood-sticks3"
            and hashlib.sha256(image[:-32]).digest() == image[-32:], "Invalid Blood descriptor or digest")


def build(folder, bank, expected):
    sys.path.insert(0, str(ROOT / "device"))
    try:
        from verify import verify
    finally:
        sys.path.pop(0)
    image = (folder / "blood.bin").read_bytes()
    elf = (folder / "blood.elf").read_bytes()
    check_image(image, expected)
    require((folder / "blood.sha256").read_text().splitlines()
            == [f"{expected}  blood.bin", f"{sha(elf)}  blood.elf"], "Build manifest mismatch")
    rows = [line.split() for line in (folder / "blood.sym").read_text().splitlines()]
    symbols = {row[2]: int(row[0], 16) for row in rows if len(row) == 3}
    for name in ("boot", "step", "draw", "focus", "colors", "study"):
        require(any(len(row) == 3 and row[1:] == ["T", "bj_" + name] for row in rows),
                f"Missing bj_{name}")
    verify(image, elf, symbols, bank.read_bytes())
    return image


def usb(port, mac, serial=None):
    require(port.parent == Path("/dev/serial/by-id") and port.is_symlink()
            and mac in port.name.lower() and port.is_char_device()
            and os.access(port, os.R_OK | os.W_OK), "Need the authorized, accessible by-id link")
    node = port.resolve(strict=True)
    require(node.parent == Path("/dev") and re.fullmatch(r"ttyACM[0-9]+", node.name),
            "Expected a native USB serial device")
    result = subprocess.check_output(["udevadm", "info", "-q", "property", node], text=True, timeout=10)
    props = dict(line.split("=", 1) for line in result.splitlines() if "=" in line)
    require((props.get("ID_VENDOR_ID"), props.get("ID_MODEL_ID")) == ("303a", "1001")
            and props.get("ID_SERIAL_SHORT", "").lower() == mac and node.samefile(port),
            "USB identity mismatch")
    if serial is not None:
        require(serial.exclusive and os.path.samestat(os.fstat(serial.fileno()), port.stat()),
                "Serial connection changed")


def check_chip(chip, mac, *, rom):
    require(not chip.secure_download_mode and chip.IS_STUB != rom
            and chip.CHIP_NAME == "ESP32-S3" and chip.uses_usb_jtag_serial()
            and bytes(chip.read_mac()).hex(":") == mac, "Unexpected connection, chip or MAC")
    if rom:
        require(not chip.sync_stub_detected and not chip.stub_is_disabled, "Expected unrestricted ROM")
        info = chip.get_security_info()
        require(info["chip_id"] == 9 and info["flags"] == 0 and info["flash_crypt_cnt"] == 0,
                "Unexpected security info")
    require(not chip.get_secure_boot_enabled() and not chip.get_flash_encryption_enabled(),
            "Secure boot or encryption detected")
    require(chip.get_chip_description().startswith("ESP32-S3-PICO-1 (LGA56)")
            and chip.get_flash_cap() == 1 and chip.get_psram_cap() == 1,
            "Expected PICO-1 with 8 MiB each of flash and PSRAM")


@contextlib.contextmanager
def connection(port, mac):
    import esptool
    require(esptool.__version__ == "4.9.0" and esptool.load_config_file()[1] is None,
            "Use esptool 4.9.0 without custom configuration")
    usb(port, mac)
    chip = esptool.CHIP_DEFS["esp32s3"](str(port), 115200)
    try:
        usb(port, mac, chip._port)
        chip.connect("usb_reset", 3)
        check_chip(chip, mac, rom=True)
        usb(port, mac, chip._port)
        stub = chip.run_stub()
        stub.change_baud(921600)

        def guard():
            require(stub._port is chip._port, "Lost connection")
            usb(port, mac, stub._port)
            check_chip(stub, mac, rom=False)
            require(esptool.detect_flash_size(stub) == "8MB" and stub.FLASH_SECTOR_SIZE == SECTOR,
                    "Unexpected flash geometry")

        guard()
        stub.flash_set_parameters(SIZE)
        yield stub, guard, esptool.write_flash
    finally:
        chip._port.close()


def private(path, directory):
    info = path.lstat()
    require(info.st_uid == os.getuid() and not info.st_mode & 0o077
            and (stat.S_ISDIR(info.st_mode) if directory else stat.S_ISREG(info.st_mode))
            and path.resolve() == path and not path.is_relative_to(ROOT),
            "Require a private, owned path outside this repository without symlinks")


def sync_dir(folder):
    fd = os.open(folder, os.O_DIRECTORY | os.O_RDONLY)
    try:
        os.fsync(fd)
    finally:
        os.close(fd)


def save(folder, name, data):
    path = folder / name
    with path.open("xb") as stream:
        stream.write(data)
        stream.flush()
        os.fchmod(stream.fileno(), 0o400)
        os.fsync(stream.fileno())
    require(path.read_bytes() == data, "Backup readback differs")


def install_plan(original, image, mac):
    stock(original)
    end = APP + (len(image) + SECTOR - 1) // SECTOR * SECTOR
    require(APP < end <= LIMIT, "Write exceeds app0")
    result = original[:APP] + image + original[APP + len(image):]
    rollback = original[APP:end]
    require(result[:APP] + rollback + result[end:] == original, "Rollback simulation failed")
    plan = dict(version=1, mac=mac, operation="install", start=APP, end=end, image=sha(image),
                before=sha(original), after=sha(result), rollback=sha(rollback))
    return result, plan


def recovery(folder, mac, image_sha, backup_sha):
    private(folder, True)

    def load(name):
        private(folder / name, False)
        return (folder / name).read_bytes()

    original = load("flash.bin")
    require(sha(original) == backup_sha and load("flash-copy.bin") == original, "Wrong original backup")
    image = load("app.bin")
    check_image(image, image_sha, for_recovery=True)
    installed, plan = install_plan(original, image, mac)
    require(json.loads(load("plan.json")) == plan and load("rollback.bin") == original[APP:plan["end"]],
            "Invalid recovery set or device pairing")
    return image, original, installed


def backup(folder, first, second, image, plan):
    require(len(first) == SIZE and first == second and sha(first) == plan["before"],
            "Full backup reads disagree")
    for name, data in (("flash.bin", first), ("flash-copy.bin", second), ("app.bin", image),
                       ("rollback.bin", first[APP:plan["end"]]),
                       ("plan.json", (json.dumps(plan, indent=2) + "\n").encode())):
        save(folder, name, data)
    sync_dir(folder)
    sync_dir(folder.parent)


def program(stub, guard, writer, expected, end):
    require(len(expected) == SIZE and APP < end <= LIMIT and end % SECTOR == 0,
            "Invalid programming range")
    # Keep the vetted bytes in memory. Disable esptool's automatic serial reconnect.
    payload = io.BytesIO(expected[APP:end])
    payload.name = "app0.bin"
    args = SimpleNamespace(addr_filename=[(APP, payload)], compress=True, no_compress=False,
                           force=False, encrypt=False, encrypt_files=None, erase_all=False,
                           no_stub=False, flash_mode="keep", flash_freq="keep", flash_size="keep")
    stub.WRITE_FLASH_ATTEMPTS = 1
    guard()
    print(f"Programming only [{APP:#x}, {end:#x})", flush=True)
    writer(stub, args)
    guard()
    actual = stub.read_flash(0, SIZE)
    require(actual == expected, "Full readback mismatch. Keep the backup. No reset requested.")
    return actual


def transaction(options, image, previous, folder, stub, guard, writer):
    print("Reading all 8 MiB", flush=True)
    guard()
    first = stub.read_flash(0, SIZE)
    layout(first)
    if options.action == "verify":
        require(first[APP:APP + len(image)] == image, "Installed image differs")
        guard()
        print("Application and release layout match. Requesting a reset.", flush=True)
        stub.watchdog_reset()
        return
    if options.action == "install":
        expected, plan = install_plan(first, image, options.mac)
    else:
        expected, installed = previous
        _, plan = install_plan(expected, image, options.mac)
        end = plan["end"]
        require(first[:APP] == installed[:APP] and first[end:] == installed[end:],
                "Data outside the transaction changed. Manual review required.")
        if first != installed:
            # Interrupted programming can leave original, new or erased pages.
            # Unknown content is never an automatic rollback candidate.
            for start in range(APP, end, 256):
                page = slice(start, start + 256)
                require(first[page] in (installed[page], expected[page], b"\xff" * 256),
                        "Unknown app content. Manual review required.")
            digest = sha(first)
            print("Observed flash SHA-256", digest, flush=True)
            require(options.interrupted_sha256 == digest and first != expected,
                    "Unexpected state. Review the interrupted write before recovery.")
        plan.update(operation="restore", before=sha(first), after=sha(expected), rollback=sha(first[APP:end]))
    print("Repeating full read for private backup", flush=True)
    guard()
    second = stub.read_flash(0, SIZE)
    backup(folder, first, second, image, plan)
    if options.action == "install":
        require(recovery(folder, options.mac, options.sha256, plan["before"]) == (image, first, expected),
                "On-disk rollback verification failed")
    print("Backup verified. Original SHA-256", plan["before"], flush=True)
    actual = program(stub, guard, writer, expected, plan["end"])
    save(folder, "readback.bin", actual)
    sync_dir(folder)
    guard()
    print("All 8 MiB match. Requesting a reset.", flush=True)
    stub.watchdog_reset()


def arguments():
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument("action", choices=("install", "verify", "restore"))
    parser.add_argument("--board", required=True, choices=["sticks3"])
    parser.add_argument("--port", required=True, type=Path)
    parser.add_argument("--mac", required=True, type=str.lower)
    parser.add_argument("--sha256", required=True, type=str.lower, help="Expected Blood app SHA-256")
    parser.add_argument("--image-dir", type=Path)
    parser.add_argument("--bank", type=Path)
    parser.add_argument("--restore-from", type=Path)
    parser.add_argument("--backup-sha256", type=str.lower)
    parser.add_argument("--interrupted-sha256", type=str.lower, help="Reviewed partial flash hash for recovery")
    opts = parser.parse_args()
    require(re.fullmatch(r"(?:[0-9a-f]{2}:){5}[0-9a-f]{2}", opts.mac), "Invalid MAC")
    for value in (opts.sha256, opts.backup_sha256, opts.interrupted_sha256):
        require(value is None or re.fullmatch(r"[0-9a-f]{64}", value), "Invalid SHA-256")
    if opts.action == "restore":
        require(opts.restore_from and opts.backup_sha256 and not opts.image_dir and not opts.bank,
                "Restore requires --restore-from and --backup-sha256 instead of build paths")
    else:
        require(opts.image_dir and opts.bank and not opts.restore_from and not opts.backup_sha256
                and not opts.interrupted_sha256, "Supply only --image-dir and --bank with the pairing")
    return opts


def main():
    os.umask(0o077)
    opts = arguments()
    folder = previous = None
    if opts.action == "restore":
        image, original, installed = recovery(opts.restore_from, opts.mac, opts.sha256, opts.backup_sha256)
        previous = original, installed
    else:
        image = build(opts.image_dir, opts.bank, opts.sha256)
    if opts.action != "verify":
        base = Path.home() / ".local/state/bj-blood-sticks3"
        parent = base / opts.mac.replace(":", "")
        for path in (base, parent):
            path.mkdir(parents=True, exist_ok=True, mode=0o700)
            private(path, True)
            sync_dir(path.parent)
        require(shutil.disk_usage(parent).free >= 8 * 2**30 + 128 * 2**20, "Insufficient disk reserve")
        folder = Path(tempfile.mkdtemp(prefix=opts.action + "-", dir=parent))
        private(folder, True)
        print("Private transaction folder", folder, flush=True)
    with connection(opts.port, opts.mac) as (stub, guard, writer):
        transaction(opts, image, previous, folder, stub, guard, writer)


if __name__ == "__main__":
    try:
        main()
    except (Exception, KeyboardInterrupt) as error:
        sys.exit(f"Stopped. {error or 'Interrupted'}. Preserve any backup and review before retrying.")
