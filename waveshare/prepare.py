"""Assemble or compare the standalone Waveshare compiler inputs offline."""
import argparse
import os
from pathlib import Path
import shutil
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SHARED = ("app.c", "runtime.c", "build.sh", "lower.py", "package.blood")
DEVICE = ("bank.py", "boot.S", "build.sh", "cpu.c", "device.h", "hw.h", "psram.c",
          "sticks3.ld", "verify.py")
ROUND_DEVICE = ("audio.c", "board.c", "platform.c", "round_board.h")
ROUND = ("canvas", "charts", "display", "lists", "study", "study_chart", "study_story", "table")


def sources():
    files = {}

    def add(folder, name):
        path = folder / name
        if name in files or not path.is_file() or path.resolve() != path:
            raise ValueError(f"missing, duplicate or linked input {name}")
        files[name] = path.read_text(encoding="utf-8")

    for name in SHARED:
        add(ROOT, name)
    for path in sorted((ROOT / "src").glob("*.blood")):
        add(ROOT, f"src/{path.name}")
    for name in ROUND:
        add(HERE, f"src/round_{name}.blood")
    for name in DEVICE:
        add(ROOT, f"device/{name}")
    for name in ROUND_DEVICE:
        add(HERE, f"device/{name}")

    def sub(name, before, after, count=1):
        if files[name].count(before) != count:
            raise ValueError(f"review Waveshare adaptation in {name} for {before!r}")
        files[name] = files[name].replace(before, after)

    # Keep both draw exports available when building trainer.main as LLVM IR.
    sub("package.blood", '"bj_study"]', '"bj_study", "bj_round"]')
    sub("src/main.blood", "assert draw(mut s,mut f,a)== -1",
        "assert draw(mut s,mut f,a)== -1\n    let sample=[0u16;1]\n"
        "    assert draw_round(mut s,mut sample,a,f)== -1")
    sub("lower.py", '"bj_study"}', '"bj_study","bj_round"}')
    sub("lower.py", '"gfx_image", "gfx_label_box"',
        '"gfx_image", "gfx_label_box", "rd_sprite", "rd_text", "rd_band"', 2)
    sub("lower.py", "hidden fastcc i8 @blood",
        "(?:hidden|internal) fastcc (?:i8|noundef i32) @blood")

    # The round layout groups five final count pages and uses two buttons.
    sub("src/main.blood", "if p<6 {3i32} else {9i32}", "if p<6 {3i32} else {5i32}")
    sub("src/main.blood", "v!=V_AUDIO_VOLUME && v!=V_CARD_BACK_PREVIEW", "v!=V_AUDIO_VOLUME")
    sub("src/navigation.blood", "V_DISPLAY=>match i {2=>4,3=>2,_=>i}",
        "V_DISPLAY=>match i {2=>4,_=>i}")
    sub("src/navigation.blood", "        if i==2 && ev==HOLD_B {cycle(mut s)\n"
        "            return true}\n        sound(mut s,yes(ev==HOLD_B),false)",
        "        sound(mut s,0,false)")
    sub("src/navigation.blood", "s[field]=if ev==HOLD_B {4} else if", "s[field]=if")

    # Retain the compact frame as an input to the 466 x 466 renderer.
    sub("app.c", '#include "trainer.h"', '#include "trainer.h"\n#include "device/round_board.h"')
    sub("app.c", "    int pair;\n    do { pair=bj_colors(device_random()); } while(pair<0);",
        "    int pair=1; /* AMOLED black with red backs */")
    sub("app.c", "    if (bj_draw(STATE,device_pixels,DEVICE_WIDTH*DEVICE_HEIGHT,device_bank,\n"
        "            (size_t)(device_bank_end-device_bank))!=1) failed=3;",
        """    uint16_t *canvas=(uint16_t*)round_pixels();
    size_t n=(size_t)(device_bank_end-device_bank);
    if(!canvas || bj_draw(STATE,device_pixels,32400,device_bank,n)!=1 ||
       bj_round(STATE,canvas,217156,device_bank,n,device_pixels,32400)!=1) failed=3;""")
    sub("app.c", "return button==0 && S[4096]==83 && S[4097]<2 ? 3000:850;",
        "(void)button; return 850;")

    # QFN56 ESP32-S3R8 and the 32 MiB DIO layout with a dedicated Blackjack slot.
    sub("device/boot.S", "bj-blood-sticks3", "bj-blood-waveshare175c")
    sub("device/build.sh", "--flash_mode qio --flash_size 8MB", "--flash_mode dio --flash_size 32MB")
    sub("device/build.sh", "sticks3.ld", "waveshare.ld")
    sub("device/sticks3.ld", "physical 0x10000", "physical 0x200000")
    files["device/waveshare.ld"] = files.pop("device/sticks3.ld")
    sub("device/psram.c", "ESP32-S3-PICO-1", "ESP32-S3R8")
    sub("device/psram.c", "(REG(0x60007050u)>>21)&7)!=1", "(REG(0x60007050u)>>21)&7)!=0")
    sub("device/psram.c", "sticks3.ld", "waveshare.ld")
    verify = "device/verify.py"
    sub(verify, "6 * 1024**2", "0x570000")
    sub(verify, r'b"\0\x3f"', r'b"\x02\x5f"')
    sub(verify, "QIO 80 MHz 8 MB", "DIO 80 MHz 32 MB")
    sub(verify, "bj-blood-sticks3", "bj-blood-waveshare175c")
    sub(verify, '("snapshot", 64800), ', '')
    sub(verify, "app0 @ 0x10000", "Blackjack @ 0x200000")
    sub(verify, "invalid StickS3", "invalid Waveshare")
    # The constant opening palette leaves bj_colors unreferenced at the final link.
    sub(verify, '    print(f"ESP32-S3',
        '    require(all(symbols.get("bj_"+s) for s in ("round","step","boot","draw","study","focus")), "Blood exports")\n'
        '    print(f"ESP32-S3')
    return {path: text.encode("utf-8") for path, text in files.items()}


def compare(game, files):
    if game.is_symlink() or not game.is_dir():
        raise ValueError("expected a regular generated source directory")
    found = set()
    for item in game.rglob("*"):
        name = item.relative_to(game).as_posix()
        if item.is_symlink() or not (item.is_file() or item.is_dir()):
            raise ValueError(f"unexpected link or special file {name}")
        if item.is_file():
            found.add(name)
    changed = {name for name in found & files.keys() if (game / name).read_bytes() != files[name]}
    changed.update(found ^ files.keys())
    if changed:
        raise ValueError("generated source differs in " + ", ".join(sorted(changed)) +
                         ". Use a fresh WAVESHARE_OUT after source changes.")


def prepare(out, files):
    out = out.resolve()
    if out.is_relative_to(ROOT) or ROOT.is_relative_to(out):
        raise ValueError("WAVESHARE_OUT must be a private directory outside the source tree")
    for path in (out, out / "build", out / "firmware"):
        path.mkdir(parents=True, mode=0o700, exist_ok=True)
        stat = path.stat()
        if path.is_symlink() or stat.st_uid != os.getuid() or stat.st_mode & 0o077:
            raise ValueError(f"expected an owned private directory (mode 0700) at {path}")
    game = out / "game"
    if not game.exists() and not game.is_symlink():
        stage = Path(tempfile.mkdtemp(prefix="stage-", dir=out))
        try:
            for name, data in files.items():
                item = stage / name
                item.parent.mkdir(exist_ok=True)
                item.write_bytes(data)
                if name.endswith(".sh"):
                    item.chmod(0o700)
            stage.rename(game)
        finally:
            if stage.exists():
                shutil.rmtree(stage)
    compare(game, files)


def main():
    os.umask(0o077)
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--stage", type=Path, metavar="WAVESHARE_OUT")
    action.add_argument("--check", type=Path, metavar="GAME_DIR")
    args = parser.parse_args()
    try:
        files = sources()
        if args.stage is not None:
            prepare(args.stage, files)
        else:
            compare(args.check, files)
    except (ValueError, OSError) as exc:
        parser.exit(1, f"Source check failed: {exc}\n")
    print(f"PASS {len(files)} Waveshare compiler inputs")


if __name__ == "__main__":
    main()
