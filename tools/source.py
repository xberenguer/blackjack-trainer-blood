"""Import the exact v0.12.24 source supplied for this private build."""
import argparse
import hashlib
import io
import os
import tempfile
import zipfile
from pathlib import Path, PurePosixPath

DIGEST = "afba972209622653ee1907ac7cebf7f3be97b97958f67962797ce3585d983114"
REVISION = "60b75ea58fa9351d547349acd54545d49a634e3b"
PREFIX = "blackjack-trainer-0.12.24/"

def source(path, dest):
    data=path.read_bytes()
    if hashlib.sha256(data).hexdigest()!=DIGEST:
        raise SystemExit("Expected the approved v0.12.24 ZIP. SHA-256 mismatch.")
    dest=dest.absolute()
    if dest.is_symlink():
        raise SystemExit("Choose a real directory.")
    dest.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(io.BytesIO(data)) as archive, tempfile.TemporaryDirectory(dir=dest.parent) as temp:
        if archive.comment!=REVISION.encode():
            raise SystemExit("Unexpected source revision.")
        root=Path(temp)/"supplied"
        names=set()
        for item in archive.infolist():
            if item.is_dir():
                continue
            name=item.filename.removeprefix(PREFIX)
            rel=PurePosixPath(name)
            if (name==item.filename or rel.is_absolute() or ".." in rel.parts or
                    not rel.name or name in names or item.external_attr >> 28==10):
                raise SystemExit("Unexpected archive entry.")
            names.add(name)
            target=root/name
            target.parent.mkdir(parents=True,exist_ok=True)
            target.write_bytes(archive.read(item))
            if item.external_attr >> 16 & 0o111:
                target.chmod(0o700)
        if len(names)!=1641:
            raise SystemExit("Incomplete archive.")
        if dest.exists():
            found={p.relative_to(dest).as_posix() for p in dest.rglob("*") if not p.is_dir() or p.is_symlink()}
            if names!=found or any((dest/p).is_symlink() or not (dest/p).is_file()
                                  or (dest/p).read_bytes()!=(root/p).read_bytes() for p in names):
                raise SystemExit("Destination differs. No files replaced.")
        else:
            root.rename(dest)
    print("Verified",len(names),"files from",REVISION)

if __name__=="__main__":
    os.umask(0o077)
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive",type=Path)
    parser.add_argument("dest",type=Path)
    args=parser.parse_args()
    source(args.archive,args.dest)
