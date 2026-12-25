"""Make an offline private preview. Its inlined banks must stay out of source control."""
import base64
import os
from pathlib import Path
import sys
os.umask(0o077)
build=Path(sys.argv[1])
out=build/'Play Blood.html'
page=Path(__file__).with_name('preview.html').read_text()
for token,file in [('WASM','trainer.wasm'),('BANK','bank.bin')]:
    page=page.replace('@@'+token+'@@',base64.b64encode((build/file).read_bytes()).decode())
out.write_text(page)
print(out)
