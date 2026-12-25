"""Prepare verified build inputs or stage only the public GitHub Pages player."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import sys
import time
import urllib.error
import urllib.request

from check_release import wasm_record

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'device'))
from verify import FILES, check_bank

LOCK = json.loads((ROOT / 'release.lock.json').read_text())
UPSTREAM = 'https://raw.githubusercontent.com/xberenguer/blackjack-trainer/' + LOCK['upstream']['commit'] + '/'
BANK = LOCK['private_build']['files']['bank.bin']
PARTS = [(f'assets/{name}.bin', size, digest) for name, size, digest in FILES[:-1]]
# The source ships compressed studies. Verify them before expanding them.
PARTS.append(('src/reference_studies_data.bin', 117013,
              '0ec9e936bafab4ec58332c683a620bd3abbc2c63adcea7348b53b90aea373b20'))


def digest(data):
    return hashlib.sha256(data).hexdigest()


def fresh(out):
    if out.resolve().is_relative_to(ROOT):
        raise SystemExit('Use a new directory outside the checkout.')
    out.mkdir(parents=True, exist_ok=False)


def fetch_component(url, size):
    for attempt in range(3):
        try:
            with urllib.request.urlopen(url, timeout=60) as response:
                return response.read(size + 1)
        except urllib.error.HTTPError as error:
            error.close()
            if error.code not in (408, 500, 502, 503, 504) or attempt == 2:
                raise
            time.sleep(1 << attempt)


def inputs(out):
    fresh(out)
    for path, size, sha in PARTS:
        data = fetch_component(UPSTREAM + path, size)
        if len(data) != size or digest(data) != sha:
            raise SystemExit(f'Upstream {path} differs from the pinned input.')
        target = out / path
        target.parent.mkdir(exist_ok=True)
        target.write_bytes(data)
        print('Verified', path)


def substitute(text, marker, replacement):
    if text.count(marker) != 1:
        raise SystemExit(f'Check preview template marker {marker}')
    return text.replace(marker, replacement)


def site(build, out, compiler):
    """Use only the tested compact build. Never copy the bank or a private preview."""
    bank = (build / 'bank.bin').read_bytes()
    check_bank(bank)
    if digest(bank) != BANK['sha256'] or len(bank) != BANK['bytes']:
        raise SystemExit('The assembled bank differs from release.lock.json.')
    wasm = (build / 'trainer.wasm').read_bytes()
    if not wasm.startswith(b'\0asm\x01\0\0\0'):
        raise SystemExit('Invalid WebAssembly header.')
    record = wasm_record(LOCK['private_build'])
    if len(wasm) != record['bytes'] or digest(wasm) != record['sha256']:
        raise SystemExit('Browser module differs from the selected release profile.')
    spec = dict(base=UPSTREAM, parts=PARTS, bank=BANK,
                module=['trainer.wasm', len(wasm), digest(wasm)])
    tools = ROOT / 'tools'
    html = (tools / 'preview.html').read_text()
    loader = (tools / 'web.js').read_text()
    html = substitute(html, 'data-build="offline"', 'data-build="web"')
    html = substitute(html, "default-src 'none';",
                      "default-src 'none';connect-src 'self' https://raw.githubusercontent.com;")
    html = substitute(html, '<!-- web loading -->',
                      '<p id="loading" role="status">Loading the game…</p>')
    html = substitute(html, '<!-- web credits -->',
                      '<p class="credits"><a href="notices.txt">Blood runtime notices</a></p>')
    html = substitute(html, 'The preview runs offline with the supplied game files.',
                      'The player loads the original assets from GitHub. No session is saved.')
    before, inputs = html.split('// Offline inputs')
    _, engine = inputs.split('// Shared engine')
    loader = substitute(loader, '/* game files */', json.dumps(spec, separators=(',', ':')))
    engine, after = engine.split('</script>')
    html = before + loader + '\nfunction run(moduleBytes, assets) {\n' + engine + '\n}\n</script>' + after
    if '@@BANK@@' in html or '@@WASM@@' in html:
        raise SystemExit('Unresolved template.')
    notices = [compiler / name for name in ('LICENSE', 'THIRD-PARTY-NOTICES.md', 'UNICODE-LICENSE.txt')]
    fresh(out)
    (out / 'index.html').write_text(html)
    (out / 'trainer.wasm').write_bytes(wasm)
    (out / 'notices.txt').write_text('\n\n'.join(f.read_text() for f in notices))
    print('Staged Blood web player with module SHA-256', digest(wasm))


if __name__ == '__main__':
    os.umask(0o077)
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    fetch = commands.add_parser('inputs', help='fetch four verified inputs for the host tests')
    fetch.add_argument('dest', type=Path)
    stage = commands.add_parser('site', help='package the tested build for GitHub Pages')
    stage.add_argument('build', type=Path)
    stage.add_argument('dest', type=Path)
    stage.add_argument('--compiler-dir', type=Path, help='directory containing the Blood license files')
    args = parser.parse_args()
    if args.command == 'inputs':
        inputs(args.dest)
    else:
        compiler = args.compiler_dir
        if not compiler:
            binary = shutil.which('blood')
            if not binary:
                parser.error('Set PATH to the Blood installation, or specify --compiler-dir.')
            compiler = Path(binary).resolve().parent
        site(args.build, args.dest, compiler)
