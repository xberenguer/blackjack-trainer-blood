"""Inspect the project, host build and linked firmware offline. No USB."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from check_release import wasm_record

PROJECT = Path(__file__).resolve().parents[1]
ROOT = PROJECT
TOOLS = Path(os.environ.get("BLOOD_ESP_TOOLS") or ROOT.parent / ".local")
BUILD = Path(os.environ.get("BUILD") or TOOLS / "port-build")
OUT = Path(os.environ.get("BLOOD_DEVICE_OUT") or TOOLS / "port-device")
PREFIX = os.environ.get("CROSS_COMPILE") or str(TOOLS / "packages/xtensa-esp32s3-elf/bin/xtensa-esp32s3-elf-")
CALLS = {
    "app_init": {"bj_colors", "bj_boot"},
    "app_step": {"bj_step", "bj_study"},
    "app_presented": {"bj_step"},
    "app_render": {"bj_draw"},
    "app_status": {"bj_focus"},
}
EXPORTS = set().union(*CALLS.values())
LINKED = EXPORTS.copy()
REFILLS = {"gfx_image", "gfx_label_box"}
C_SOURCES = {"app.c", "runtime.c", "board.c", "cpu.c", "psram.c", "audio.c", "platform.c"}
LOADS = ["boot.o", "cpu.o", "psram.o", "board.o", "audio.o", "platform.o", "user-0.o", "user-1.o", "blood.o", "libgcc.a"]
TRAINER = r"blood\$trainer_trainer\.(\w+)\$[0-9a-f]{32}"


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def run(*cmd):
    return subprocess.check_output(cmd, text=True, env=dict(os.environ, LC_ALL="C"), timeout=30)


def audit_sources():
    sources = set()
    for folder, dirs, files in os.walk(ROOT):
        dirs[:] = [d for d in dirs if d != ".git"]
        for name in files:
            path = Path(folder) / name
            require(not name.lower().endswith((".rs", ".rs.in"))
                    and name.lower() not in {"cargo.toml", "cargo.lock"},
                    f"Unexpected Rust input in the public source tree: {path.relative_to(ROOT)}")
            if name.endswith(".blood"):
                sources.add(path)
    files = sorted(p for p in (ROOT / "src").rglob("*") if p.is_file())
    require(files and all(p.suffix == ".blood" and not p.is_symlink() for p in files),
            "Unexpected trainer input")
    code = "\n".join(p.read_text() for p in files)
    package = ROOT / "package.blood"
    round_files = set()
    if ROOT == PROJECT:
        names = ("canvas", "display", "lists", "table", "charts", "study", "study_chart", "study_story")
        round_files = {PROJECT / "waveshare" / "src" / ("round_" + n + ".blood") for n in names}
        require(all(f.is_file() and not f.is_symlink() for f in round_files), "Missing round sources")
    require(not package.is_symlink() and sources == set(files) | {package} | round_files,
            "Unexpected Blood inputs")
    manifest = package.read_text()
    require('src: "src"' in manifest and 'entry: "trainer.main"' in manifest
            and set(re.findall(r'"(bj_\w+)"', manifest)) == EXPORTS, "Blood manifest differs")
    require(set(re.findall(r'@export\("([^"]+)"\)', code)) == EXPORTS, "Unexpected Blood exports")
    build = (ROOT / "build.sh").read_text()
    link = (ROOT / "device/build.sh").read_text()
    require("build trainer.main" in build and "--emit ir" in build
            and 'lower.py "$ir" "$out/blood.o"' in build
            and 'device/build.sh "$out/bank.bin" app.c runtime.c "$out/blood.o"' in build
            and 'boot.o cpu.o psram.o board.o audio.o platform.o "${objs[@]}" -lgcc' in link
            and "-nostdlib" in link, "Review build or link recipe changes")
    size = sum(path.stat().st_size for path in sources)
    print(f"1. Source | {len(sources)} .blood files ({size:,} bytes), including package.blood "
          f"and {len(files)} files in src. Zero Rust sources or templates.")
    return set(re.findall(r"\bfn\s+(\w+)\s*\(", code))


def audit_build():
    header = (BUILD / "trainer.h").read_text()
    require(set(re.findall(r"extern int32_t (\w+)\(", header)) == EXPORTS, "Header and manifest differ")
    wasm = json.loads(run("node", "-e", """
        const m = new WebAssembly.Module(require("node:fs").readFileSync(process.argv[1]));
        console.log(JSON.stringify([WebAssembly.Module.imports(m), WebAssembly.Module.exports(m)]));
    """, BUILD / "trainer.wasm"))
    require(not wasm[0] and {x["name"] for x in wasm[1] if x["kind"] == "function"
                             and x["name"].startswith("bj_")} == EXPORTS, "Unexpected WASM interface")
    ir = (BUILD / "blood.ll").read_text()
    require('target triple = "xtensa-none-elf"' in ir
            and set(re.findall(r"^define i32 @(\w+)\(", ir, re.M)) == EXPORTS, "Unexpected lowered IR")
    obj = BUILD / "blood.o"
    global_symbols = run(PREFIX + "nm", "-g", obj)
    require(set(re.findall(r"^\w+ \w (\S+)$", global_symbols, re.M)) == EXPORTS, "Unexpected object exports")
    imports = set(re.findall(r"^ +U (\S+)$", global_symbols, re.M))
    internal = set(re.findall(r"^\w+ t (blood\$\S+)$", run(PREFIX + "nm", obj), re.M))
    ir_names = set(re.findall(r'^define [^\n]+@"(blood\$[^"]+)"', ir, re.M))
    require(internal and internal <= ir_names, "Object symbols absent from Blood IR")
    points = re.findall(r'^define internal fastcc (?:i8|noundef i32) @"' + TRAINER +
                        r'"\([^\n]+\{\nentry_alloca:\n  call void @audio_refill\(\)$', ir, re.M)
    require(set(points) == REFILLS and ir.count("@audio_refill") == len(REFILLS) + 1
            and "audio_refill" in imports, "Unexpected renderer DMA checkpoints")
    print("2. Build | Manifest, C header, WASM, Xtensa IR and object agree on", ", ".join(sorted(EXPORTS)))
    return imports, internal


def audit_link(source_names, imports, internal):
    elf = OUT / "blood.elf"
    listing = run(PREFIX + "nm", "-n", elf)
    require(listing == (OUT / "blood.sym").read_text(), "Stale symbol listing")
    require(not run(PREFIX + "nm", "-u", elf).strip(), "Unresolved executable symbols")
    symbols = {row[2]: int(row[0], 16) for line in listing.splitlines() if len(row := line.split()) == 3}
    require({n for n in symbols if n.startswith("bj_")} == LINKED, "ELF exports differ")
    retained = {n for n in symbols if n.startswith("blood$trainer_trainer.")}
    require(retained == internal and all((m := re.fullmatch(TRAINER, n)) and m[1] in source_names
                                         for n in retained), "Unexpected linked trainer functions")
    files = set(re.findall(r"\bFILE\s+LOCAL\s+DEFAULT\s+ABS\s+(\S+)",
                           run(PREFIX + "readelf", "-sW", elf), re.M))
    require(C_SOURCES <= files and all(f in C_SOURCES | {"ld-temp.o", "libgcc2.c"}
                                      or re.fullmatch(r"_\w+\.o", f) for f in files), "Unexpected ELF input names")
    text = (OUT / "blood.map").read_text()
    loaded = re.findall(r"^LOAD (.+)$", text, re.M)
    require([Path(x).name for x in loaded] == LOADS, "Unexpected linker inputs")
    regions = {}
    helpers = []
    for section, address, size, owner in re.findall(
            r"^ (\.\S+)\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)[ \t]+(.+)$", text, re.M):
        start = int(address, 16)
        stop = start + int(size, 16)
        if start and start < stop:
            regions[section] = (start, stop, owner)
            if section == ".text" and owner.startswith(loaded[-1] + "("):
                helpers.append((start, stop))

    def owned(name, owner, section=None):
        start, stop, obj = regions[section or ".text." + name]
        require(obj == owner and start <= symbols[name] < stop, f"Wrong linked origin for {name}")

    for name in LINKED | retained:
        owned(name, loaded[-2])
    for name, owner in zip(("cpu_start", "study_memory", "board_init", "audio_init", "device_main"), loaded[1:6], strict=True):
        owned(name, owner)
    owned("device_entry", "boot.o", ".vectors")
    owned("device_bank", "boot.o", ".bank")
    for name in imports:
        if name.startswith("__blood_"):
            owned(name, "user-1.o")
        elif name == "audio_refill":
            owned(name, "audio.o")
        elif name in {"memcpy", "memset", "memmove"}:
            owned(name, "platform.o")
        else:
            require(any(lo <= symbols[name] < hi for lo, hi in helpers), f"Non-libgcc helper {name}")
    # Xtensa emits an indirect windowed call. Resolve its literal from
    # the final linked image, including any linker literal deduplication.
    callbacks = set()
    for caller in retained:
        short = re.fullmatch(TRAINER, caller)[1]
        if short not in REFILLS:
            continue
        code = run(PREFIX + "objdump", "-d", "--disassemble=" + caller, elf)
        load = re.search(r"\bl32r\s+(a\d+), ([0-9a-f]+)[^\n]*\n[^\n]+\bcallx8\s+\1\b", code)
        require(load, f"No renderer refill call in {short}")
        addr = int(load[2], 16)
        data = run(PREFIX + "objdump", "-s", "-j", ".flash.text",
                   f"--start-address={addr}", f"--stop-address={addr+4}", elf)
        word = struct.pack("<I", symbols["audio_refill"]).hex()
        require(f"{addr:x} {word}" in data, f"Wrong refill target in {short}")
        callbacks.add(short)
    require(callbacks == REFILLS, "Missing renderer refill calls")
    for caller, expected in CALLS.items():
        owned(caller, "user-0.o")
        code = run(PREFIX + "objdump", "-d", "--disassemble=" + caller, elf)
        calls = re.findall(r"\bcall8\s+([0-9a-f]+) <(bj_\w+)>", code)
        require({n for address, n in calls if int(address, 16) == symbols[n]} == expected,
                f"Unexpected Blood call targets from {caller}")
    print(f"3. Link | {len(retained)} internal trainer functions and {len(LINKED)} Blood exports. "
          f"Verified {sum(map(len, CALLS.values()))} C calls, {len(REFILLS)} DMA checkpoints, 7 C sources, boot.S and libgcc.")
    return symbols


def audit_image(symbols):
    from device.verify import verify

    elf = (OUT / "blood.elf").read_bytes()
    img = (OUT / "blood.bin").read_bytes()
    verify(img, elf, symbols, (BUILD / "bank.bin").read_bytes())
    # ELF32 little-endian, executable, EM_XTENSA. Compare all allocated PROGBITS
    # against the ESP image, with the ELF digest inserted by esptool.
    hdr = struct.unpack_from("<16sHHIIIIIHHHHHH", elf)
    require(hdr[0][:6] == b"\x7fELF\x01\x01" and hdr[1:3] == (2, 94) and hdr[4] == symbols["device_entry"]
            and hdr[11] == 40, "Unexpected ELF architecture or entry")
    sections = {}
    for i in range(hdr[12]):
        _, kind, flags, addr, off, length = struct.unpack_from("<6I", elf, hdr[6] + 40 * i)
        if kind == 1 and flags & 2 and length:
            sections[addr] = elf[off:off + length]
    pos = 24
    for _ in range(img[1]):
        addr, length = struct.unpack_from("<II", img, pos)
        pos += 8
        if addr:
            data = sections.pop(addr)
            if pos == 32:
                data = data[:144] + hashlib.sha256(elf).digest() + data[176:]
            require(data == img[pos:pos + length], f"ELF and image disagree at {addr:#x}")
        pos += length
    require(not sections, "Omitted ELF sections")


def main():
    global ROOT, BUILD, OUT
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--waveshare", action="store_true", help="Inspect the round build in WAVESHARE_OUT")
    args = parser.parse_args()
    key = "private_build"
    if args.waveshare:
        base = Path(os.environ.get("WAVESHARE_OUT") or TOOLS / "waveshare175c").resolve()
        ROOT, BUILD, OUT = base / "game", base / "build", base / "firmware"
        run(sys.executable, "-B", PROJECT / "waveshare/prepare.py", "--check", ROOT)
        key = "waveshare"
        CALLS["app_init"] = {"bj_boot"}
        CALLS["app_render"].add("bj_round")
        EXPORTS.add("bj_round")
        # The AMOLED uses a fixed starting pair. The linker drops the unused picker.
        LINKED.remove("bj_colors")
        LINKED.add("bj_round")
        REFILLS.update({"rd_text", "rd_sprite", "rd_band"})
    sys.path.insert(0, str(ROOT))
    product = json.loads((PROJECT / "release.lock.json").read_text())[key]
    lock = dict(product["files"])
    lock["trainer.wasm"] = wasm_record(product)
    for path in (BUILD / "trainer.wasm", BUILD / "bank.bin", OUT / "blood.bin", OUT / "blood.elf"):
        record = lock[path.name]
        require(path.stat().st_size == record["bytes"] and hashlib.sha256(path.read_bytes()).hexdigest()
                == record["sha256"], f"{path.name} differs from the release lock")
    names = audit_sources()
    imports, internal = audit_build()
    symbols = audit_link(names, imports, internal)
    audit_image(symbols)
    print("PASS | Locked outputs and all linked image sections match.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, subprocess.SubprocessError, struct.error) as error:
        sys.exit(f"Link audit failed. {error}")
