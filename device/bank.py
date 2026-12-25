"""Assemble a private, directly mapped bank from the supplied v0.12.24 source."""
import argparse
from pathlib import Path
from zlib import decompress

from verify import check_bank


def assemble(root):
    assets = root / "assets"
    parts = [(assets / f"{name}.bin").read_bytes() for name in ("fonts", "sprites", "audio")]
    studies = decompress((root / "src" / "reference_studies_data.bin").read_bytes())
    bank = b"".join([*parts, studies])
    check_bank(bank)
    return bank


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("source", nargs="?", type=Path,
                        default=Path(__file__).resolve().parents[2] / ".local" / "supplied")
    args = parser.parse_args()
    data = assemble(args.source)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(data)
    print(f"Wrote {len(data):,} bytes to {args.output}")
