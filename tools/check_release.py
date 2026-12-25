"""Validate pinned release versions and outputs offline without connecting to USB."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import re

ROOT = Path(__file__).resolve().parents[1]


def compare(path, record):
    data = path.read_bytes()
    if len(data) != record["bytes"] or hashlib.sha256(data).hexdigest() != record["sha256"]:
        raise SystemExit(f"{path.name} differs from the recorded release")
    print(f"{path.name} matches")
    return data


def wasm_record(product):
    # Select the exact tested WebAssembly artifact for this build profile.
    # Device images, ELFs and the bank always have one shared digest.
    profile = os.environ.get("BLOOD_WASM_PROFILE", "llvm-23.1.7")
    if profile == "ubuntu-18.1.3":
        return product["wasm_ubuntu_18_1_3"]
    if profile == "llvm-23.1.7":
        return product["files"]["trainer.wasm"]
    raise SystemExit(f"Unrecognized WebAssembly profile {profile}")


def check_versions(product):
    version = product["version"]
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version):
        raise SystemExit("Expected a numeric three-part release version")
    label, firmware = "v" + version, version + "-blood"
    if product["menu"] != label or product["firmware"] != firmware:
        raise SystemExit("Inconsistent release version fields")
    checks = {
        "src/lists.blood": f'if v==V_MENU {{label(mut f,a,232,6,b"{label}",',
        "device/boot.S": f'.asciz "{firmware}"',
        "device/verify.py": f'img[48:80] == b"{firmware}".ljust(',
    }
    for path, expected in checks.items():
        if (ROOT / path).read_text().count(expected) != 1:
            raise SystemExit(f"{path} disagrees with the release version")
    print(f"Port {label} and descriptor {firmware} match the release record")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--host-only", action="store_true")
    args = parser.parse_args()
    data = json.loads((ROOT / "release.lock.json").read_text())
    product = data["private_build"]
    check_versions(product)
    if args.archive:
        compare(args.archive, data["upstream"]["files"]["blackjack-trainer-0.12.24.zip"])
    files = product["files"]
    tools = Path(os.environ.get("BLOOD_ESP_TOOLS") or ROOT.parent / ".local")
    build = Path(os.environ.get("BUILD") or tools / "port-build")
    compare(build / "trainer.wasm", wasm_record(product))
    compare(build / "bank.bin", files["bank.bin"])
    if not args.host_only:
        out = Path(os.environ.get("BLOOD_DEVICE_OUT") or tools / "port-device")
        image = compare(out / "blood.bin", files["blood.bin"])
        compare(out / "blood.elf", files["blood.elf"])
        if image[48:80] != product["firmware"].encode("ascii").ljust(32, b"\0"):
            raise SystemExit("Compiled application version differs from the release record")


if __name__ == "__main__":
    main()
