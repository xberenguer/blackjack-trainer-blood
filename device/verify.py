"""Verify ESP32-S3 application layout and unmodified user-provided bank."""
import hashlib
from pathlib import Path
import struct

FILES = [
    ("fonts", 402392, "4d6f2aae8613c6a2e8db828ef36e9ff6a7b83441f6a44d5f19e99f9dc2ca65fc"),
    ("sprites", 1130120, "5a4aefe3ba89e10b419cc55ca24547adcd089a2779405d893823e84d7199c8e6"),
    ("audio", 841872, "88c32cc9c7237505f9e4b862f9af0818e70564d1459693462ddc6991c66ae344"),
    ("study", 173613, "3e6c3d68b295607864dafa77491e5f9646fa5060ca603fcdc796cc1d3e262f93"),
]
SEGMENTS = {
    "DROM": (0x3C000020, 0x3C280000),
    "IROM": (0x42280020, 0x42600000),
    "IRAM": (0x40378000, 0x40380000),
    "DRAM": (0x3FC90000, 0x3FCE0000),
}


def require(test, reason):
    if not test:
        raise SystemExit(f"invalid StickS3 image — {reason}")


def check_bank(bank):
    offset = 0
    for name, size, digest in FILES:
        part = bank[offset : offset + size]
        require(hashlib.sha256(part).hexdigest() == digest, f"{name} bank differs from v0.12.24")
        offset += size
    require(len(bank) == offset, "bank size")


def verify(img, elf, symbols, bank):
    check_bank(bank)
    require(256 < len(img) <= 6 * 1024**2, "size outside app0")
    require(img[0] == 0xE9 and img[2:4] == b"\0\x3f", "expected QIO 80 MHz 8 MB")
    require(img[12:14] == b"\x09\x00" and img[23] == 1, "chip or digest flag")
    require(hashlib.sha256(img[:-32]).digest() == img[-32:], "app SHA256")
    require(img[32:36] == bytes.fromhex("3254cdab"), "missing ESP app descriptor")
    require(img[48:80] == b"1.0.3-blood".ljust(32, b"\0"), "Blood firmware version")
    require(img[80:112] == b"bj-blood-sticks3".ljust(32, b"\0"), "application name")
    require(img[0xB0:0xD0] == hashlib.sha256(elf).digest(), "ELF SHA256 mismatch")
    require(img[212] == 16, "MMU page size")
    count, entry = img[1], struct.unpack_from("<I", img, 4)[0]
    require(3 <= count <= 16 and entry == symbols["device_entry"], "segment count or entry")
    seen = {}
    off, xor = 24, 0xEF
    for i in range(count):
        addr, n = struct.unpack_from("<II", img, off)
        off += 8
        require(n % 4 == 0 and off + n <= len(img) - 33, "segment size")
        data = img[off : off + n]
        for byte in data:
            xor ^= byte
        if addr:
            name = next((key for key, (lo, hi) in SEGMENTS.items()
                         if lo <= addr < addr + n <= hi), None)
            require(name and name not in seen, f"unexpected segment {addr:#x}")
            require(addr == SEGMENTS[name][0], f"{name} origin")
            seen[name] = (addr, addr+n)
            if name in ("IROM", "DROM"):
                require(addr - off == (0x42000000 if name == "IROM" else 0x3C000000),
                        f"unexpected {name} mapping")
                if name == "IROM":
                    require(data[symbols["device_main"] - addr] == 0x36, "entry opcode")
            if name == "DROM":
                pos = symbols["device_bank"] - addr
                require(i == 0 and pos >= 256 and pos % 16 == 0, "bank start")
                require(symbols["device_bank_end"] == addr + pos + len(bank), "bank boundary")
                require(data[pos : pos + len(bank)] == bank, "embedded bank mismatch")
        else:
            require(not any(data), "nonzero segment padding")
        off += n
    require(set(seen) == set(SEGMENTS), "missing segment")
    require((off | 15) == len(img) - 33 and img[-33] == xor, "alignment or XOR checksum")
    require(seen["IRAM"][0] == symbols["device_vectors"] < entry < seen["IRAM"][1], "vectors")
    require(seen["IROM"][0] <= symbols["device_main"] < seen["IROM"][1], "code range")
    start, end, top = (symbols[key] for key in ("__bss_start", "__bss_end", "__stack_top"))
    require(seen["DRAM"][1] <= start <= end < top == 0x3FCE0000, "SRAM overlap")
    require(top - end >= 65536, "stack space")
    for name, size in [("device_pixels", 64800), ("snapshot", 64800), ("device_state", 86016)]:
        address = symbols[name]
        require(start <= address < address + size <= end and address % 16 == 0, name)
    print(f"ESP32-S3 app0 @ 0x10000, {len(img):,} bytes, {top-end:,} bytes stack space")
    print(f"Embedded bank {len(bank):,} bytes, v0.12.24 fonts/sprites/audio/studies verified")
    print(f"SHA256 {hashlib.sha256(img).hexdigest()}")


if __name__ == "__main__":
    syms = {fields[2]: int(fields[0], 16) for line in Path("blood.sym").read_text().splitlines()
            if len(fields := line.split()) == 3}
    verify(Path("blood.bin").read_bytes(), Path("blood.elf").read_bytes(), syms,
           Path("device_bank.bin").read_bytes())
