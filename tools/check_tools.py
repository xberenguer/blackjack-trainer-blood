"""Check the ARM64 Linux toolchain without building, downloading or using USB."""

import argparse
import ctypes
import hashlib
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys


TRIPLE = "aarch64-unknown-linux-gnu"
XTENSA = "xtensa-esp32s3-elf"
PACKAGES = """argcomplete==3.9.3
bitstring==5.0.0
cffi==2.1.1
cryptography==51.0.1
ecdsa==0.19.2
esptool==4.9.0
intelhex==2.3.0
pycparser==3.12
pyserial==3.5
pyyaml==6.0.5
reedsolo==1.7.0
six==1.17.0
tibs==2.0.2"""


def require(ok, message):
    if not ok:
        raise SystemExit(f"Preflight failed. {message}")


def executable(name):
    path = shutil.which(name)
    require(path, f"Missing executable {name}")
    return Path(path).absolute()


def run(*args):
    result = subprocess.run(args, check=True, stdout=subprocess.PIPE, text=True, timeout=20)
    return result.stdout.strip()


def digest(path):
    with path.open("rb") as source:
        h = hashlib.sha256()
        for block in iter(lambda: source.read(1024 * 1024), b""):
            h.update(block)
    return h.digest()


def check(path, expected):
    require(path.is_file(), f"Missing file {path}")
    actual = digest(path).hex()
    require(actual == expected, f"SHA-256 mismatch for {path.name}, got {actual}")


def host():
    require((platform.system(), platform.machine()) == ("Linux", "aarch64"),
            "The pinned tools require ARM64 Linux.")
    print("Python", platform.python_version())
    for name in ("bash", "nice", "realpath", "mktemp", "sha256sum"):
        executable(name)
    for name in ("clang", "wasm-ld"):
        print(run(executable(name), "--version").splitlines()[0])
    blood = executable("blood").resolve()
    check(blood, "48eceb493da93ef4e7f7da98d719229f9f99392cf71f19b779f6cab2501159de")
    store = blood.parent / "std-store"
    h = hashlib.sha256()
    for path in sorted(store.rglob("*")):
        if path.is_file():
            h.update(path.relative_to(store).as_posix().encode() + b"\0")
            h.update(digest(path))
    require(h.hexdigest() == "282b92bf9d33de91c28fd4943c027d4855c803711ad4b7d745431ac14fa6c4e7",
            "Missing or different Blood std-store beside the compiler.")
    print(run(blood, "--version"))


def device(root):
    llvm = root / f"rust/toolchains/1.93.0-{TRIPLE}/lib/libLLVM.so.21.1-rust-1.93.0-stable"
    lld = root / f"esp/lib/rustlib/{TRIPLE}/bin/rust-lld"
    check(llvm, "f1d8e59a52dcdd26a73c765b7aed1a63b0ddf26245d72cd8345189e02df50f8a")
    library = ctypes.CDLL(str(llvm))
    for symbol in ("LLVMParseIRInContext", "LLVMLinkModules2", "LLVMRunPasses", "LLVMWriteBitcodeToFile"):
        require(hasattr(library, symbol), f"Missing {symbol}")
    check(lld, "2d2b4f2419057070c4844a8d17efa8b01b4a7ff9f509573a5b932d3611115a8e")
    print(llvm.name, run(lld, "-flavor", "gnu", "--version").split(" (")[0])
    prefix = str(root / f"packages/{XTENSA}/bin/{XTENSA}-")
    # lower.py always reads nm here, even if the board build overrides CROSS_COMPILE.
    nm = "45c6f7ad5872f2c0e0228fd17321b96f862fdba2a7c2941c250037ca5ab5b689"
    check(executable(prefix + "nm"), nm)
    prefix = os.getenv("CROSS_COMPILE") or prefix
    gcc = executable(prefix + "gcc")
    check(gcc, "7ff3d9fb2f49d19ad0185e5683b6d7d4b70e19a0929a73ef1f55fac92c4d30fc")
    check(executable(prefix + "nm"), nm)
    check(executable(prefix + "size"), "97e65c48c6e304d4c5f62815cfac12b0e69c71fe47f5fb1df9a4c80ce60b2bb6")
    for tool, sha in (
        ("cc1", "d7618d1d8fc8058c04d873b0179e068f1adef4c5fed69876cce12810f8483325"),
        ("as", "9b75e8b6d92b1326e59059365bd4eada3387990c80b7c630d1361104b2672bde"),
        ("ld", "ce247f3b08d0e3d39740cc69c4d319cffd6cf6372462bae92eb635446eee2854"),
    ):
        check(Path(run(gcc, f"-print-prog-name={tool}")), sha)
    check(Path(run(gcc, "-mlongcalls", "-print-libgcc-file-name")),
          "c4632cf78edc80ed5939bdcf92c689800fb25e4c05a1ff1d2eca8120b078fd97")
    require(run(gcc, "-dumpmachine") == XTENSA, "Unexpected GCC target.")
    print(run(gcc, "--version").splitlines()[0])
    python = executable(os.getenv("ESPTOOL_PYTHON") or str(root / "env/bin/python"))
    script = """from importlib.metadata import version, distribution
import sys
for name in sys.argv[1:]:
    print(name + "==" + version(name))
print(distribution("esptool").locate_file("esptool"))
"""
    versions = run(python, "-B", "-c", script, *(p.split("==")[0] for p in PACKAGES.splitlines())).splitlines()
    module = Path(versions.pop())
    require(versions == PACKAGES.splitlines(), "Python packages differ. See --requirements.")
    check(module / "bin_image.py", "1e815091141fd7cefdc736ebb1fed3a7f5ae54e3cec36055903f7f8e787f2b44")
    print(run(python, "-B", "-m", "esptool", "version").splitlines()[0])


def tests(root, host_only):
    print(run(executable(os.environ.get("CC", "cc")), "--version").splitlines()[0])
    if host_only:
        return
    print("Node", run(executable("node"), "--version"))
    prefix = os.getenv("CROSS_COMPILE") or str(root / f"packages/{XTENSA}/bin/{XTENSA}-")
    check(executable(prefix + "objdump"), "02344c789c72945c9e37132e23501a06066d2586be65b5b37f9493a36be6983d")
    check(executable(prefix + "readelf"), "f9b8369d34d3a6af7f2057d05f552e3dc0e4d8559ee476e2a9f07588efcca454")
    print("Verified Xtensa objdump and readelf.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", action="store_true", help="Skip the Xtensa and esptool checks")
    parser.add_argument("--tests", action="store_true", help="Also check the C test compiler and, for a full build, link audit tools")
    parser.add_argument("--requirements", action="store_true", help="Only print pinned Python requirements")
    args = parser.parse_args()
    if args.requirements:
        print(PACKAGES)
        return
    root = Path(os.getenv("BLOOD_ESP_TOOLS") or Path(__file__).resolve().parents[2] / ".local")
    host()
    if not args.host:
        device(root)
    if args.tests:
        tests(root, args.host)
    print("Tool checks passed.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, subprocess.SubprocessError) as error:
        sys.exit(f"Preflight failed. {error}")
